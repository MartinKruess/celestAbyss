#include "CelestFrontendProtocol.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
    bool ReadObject(const FString& Body, TSharedPtr<FJsonObject>& Object)
    {
        return FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Body), Object) && Object.IsValid();
    }

    bool IsHeaderToken(const FString& Token)
    {
        if (Token.IsEmpty() || Token.Len() > 8192) return false;
        for (TCHAR C : Token)
        {
            if (C <= TEXT(' ') || C >= 127) return false;
        }
        return true;
    }
}

bool CelestFrontendProtocol::NormalizeBaseUrl(const FString& Input, FString& Output)
{
    Output = Input.TrimStartAndEnd();
    while (Output.EndsWith(TEXT("/"))) Output.LeftChopInline(1);
    const int32 SchemeLength = Output.StartsWith(TEXT("https://")) ? 8 : Output.StartsWith(TEXT("http://")) ? 7 : 0;
    if (!SchemeLength) return false;
    const FString HostAndPath = Output.Mid(SchemeLength);
    // Keep this a base URL; credentials, fragments and queries belong nowhere here.
    if (HostAndPath.IsEmpty() || HostAndPath.StartsWith(TEXT("/")) || Output.Contains(TEXT("@")) || Output.Contains(TEXT("?")) || Output.Contains(TEXT("#"))) return false;
    for (TCHAR C : Output) if (FChar::IsWhitespace(C) || C < 32 || C == TEXT('\\')) return false;
    return true;
}

bool CelestFrontendProtocol::ParseSession(const FString& Body, bool bRequireAccount, FCelestSessionPayload& Output)
{
    TSharedPtr<FJsonObject> Object;
    FCelestSessionPayload Parsed;
    FString TokenType, RefreshExpiry;
    if (!ReadObject(Body, Object)
        || !Object->TryGetStringField(TEXT("token"), Parsed.AccessToken)
        || !Object->TryGetStringField(TEXT("tokenType"), TokenType) || TokenType != TEXT("Bearer")
        || !Object->TryGetStringField(TEXT("refreshToken"), Parsed.RefreshToken)
        || !Object->TryGetNumberField(TEXT("expiresIn"), Parsed.ExpiresInSeconds)
        || !FMath::IsFinite(Parsed.ExpiresInSeconds) || Parsed.ExpiresInSeconds <= 0 || Parsed.ExpiresInSeconds > MAX_int32
        || !Object->TryGetStringField(TEXT("refreshExpiresAt"), RefreshExpiry)
        || !FDateTime::ParseIso8601(*RefreshExpiry, Parsed.RefreshExpiresAt)
        || !IsHeaderToken(Parsed.AccessToken) || !IsHeaderToken(Parsed.RefreshToken)) return false;

    if (bRequireAccount)
    {
        const TSharedPtr<FJsonObject>* User = nullptr;
        double MaxCharacters = 0;
        if (!Object->TryGetObjectField(TEXT("userData"), User) || !User || !User->IsValid()
            || !(*User)->TryGetStringField(TEXT("_id"), Parsed.Account.AccountId) || Parsed.Account.AccountId.IsEmpty()
            || !(*User)->TryGetStringField(TEXT("username"), Parsed.Account.Username) || Parsed.Account.Username.IsEmpty()
            || !(*User)->TryGetStringField(TEXT("language"), Parsed.Account.Language)
            || !(*User)->TryGetNumberField(TEXT("maxChars"), MaxCharacters)
            || !FMath::IsFinite(MaxCharacters) || MaxCharacters < 0 || MaxCharacters > MAX_int32
            || FMath::FloorToDouble(MaxCharacters) != MaxCharacters) return false;
        Parsed.Account.MaxCharacters = static_cast<int32>(MaxCharacters);
    }
    Output = MoveTemp(Parsed);
    return true;
}

FCelestFrontendError CelestFrontendProtocol::Error(const FString& Code, int32 HttpStatus)
{
    FCelestFrontendError Result;
    Result.Code = Code;
    Result.HttpStatus = HttpStatus;
    FString Message = TEXT("Die Backend-Anfrage ist fehlgeschlagen.");
    if (Code == TEXT("INVALID_CREDENTIALS")) Message = TEXT("Benutzername oder Passwort ist falsch.");
    else if (Code == TEXT("ACCOUNT_BANNED")) Message = TEXT("Dieser Account ist gesperrt.");
    else if (Code == TEXT("INVALID_INPUT")) Message = TEXT("Bitte Benutzername und Passwort pruefen.");
    else if (Code == TEXT("INVALID_CHARACTER_INPUT")) Message = TEXT("Bitte Charakter-ID, Name und Klasse pruefen.");
    else if (Code == TEXT("CHARACTER_NOT_FOUND")) Message = TEXT("Dieser Charakter ist nicht verfuegbar.");
    else if (Code == TEXT("CLASS_STATS_NOT_CONFIGURED")) Message = TEXT("Die Werte fuer diese Charakterklasse sind noch nicht vollstaendig konfiguriert.");
    else if (Code == TEXT("CHARACTER_NAME_EXISTS")) Message = TEXT("Dieser Charaktername ist bereits vergeben.");
    else if (Code == TEXT("CHARACTER_LIMIT_REACHED")) Message = TEXT("Die maximale Charakteranzahl ist erreicht.");
    else if (Code == TEXT("CHARACTER_LIMIT_OR_ACCOUNT_UNAVAILABLE")) Message = TEXT("Die Charaktergrenze ist erreicht oder der Account ist nicht verfuegbar.");
    else if (Code == TEXT("CHARACTER_IN_USE_OR_UNAVAILABLE")) Message = TEXT("Dieser Charakter ist bereits im Spiel oder momentan nicht verfuegbar.");
    else if (Code == TEXT("INVALID_PLAY_TICKET")) Message = TEXT("Der Spieleintritt ist abgelaufen. Bitte erneut einen Charakter auswaehlen.");
    else if (Code == TEXT("DEDICATED_NOT_CONFIGURED")) Message = TEXT("Die Verbindung zum Dedicated Server ist noch nicht konfiguriert.");
    else if (Code == TEXT("REQUEST_IN_PROGRESS")) Message = TEXT("Eine Anfrage laeuft bereits.");
    else if (Code == TEXT("ALREADY_LOGGED_IN")) Message = TEXT("Bitte zuerst die aktuelle Sitzung abmelden.");
    else if (Code == TEXT("NETWORK_ERROR")) Message = TEXT("Backend nicht erreichbar oder Zeitlimit ueberschritten.");
    else if (Code == TEXT("INVALID_RESPONSE")) Message = TEXT("Das Backend hat eine ungueltige Antwort gesendet.");
    else if (Code == TEXT("INVALID_CONFIGURATION")) Message = TEXT("Die Backend-Adresse ist ungueltig.");
    else if (Code == TEXT("INVALID_SESSION") || Code == TEXT("INVALID_TOKEN") || Code == TEXT("AUTH_REQUIRED")) Message = TEXT("Die Sitzung ist abgelaufen. Bitte erneut anmelden.");
    else if (Code == TEXT("RATE_LIMITED") || HttpStatus == 429) Message = TEXT("Zu viele Versuche. Bitte kurz warten.");
    else if (HttpStatus == 503) Message = TEXT("Das Backend ist momentan nicht bereit.");
    else if (Code == TEXT("NO_GAME_INSTANCE")) Message = TEXT("Die Anfrage braucht eine laufende Frontend-Instanz.");
    Result.Message = FText::FromString(Message);
    return Result;
}

FCelestFrontendError CelestFrontendProtocol::ParseHttpError(int32 HttpStatus, const FString& Body)
{
    FString Code = TEXT("HTTP_ERROR"), Candidate;
    TSharedPtr<FJsonObject> Object;
    if (ReadObject(Body, Object) && Object->TryGetStringField(TEXT("error"), Candidate) && !Candidate.IsEmpty() && Candidate.Len() <= 96)
    {
        bool bSafe = true;
        for (TCHAR C : Candidate) if (!(C >= TEXT('A') && C <= TEXT('Z')) && !(C >= TEXT('0') && C <= TEXT('9')) && C != TEXT('_')) bSafe = false;
        if (bSafe) Code = Candidate;
    }
    auto Result = Error(Code, HttpStatus);
    FString Reason;
    if (Code == TEXT("ACCOUNT_BANNED") && Object && Object->TryGetStringField(TEXT("reason"), Reason) && Reason.Len() <= 500)
        Result.Message = FText::FromString(TEXT("Dein Account wurde gesperrt. Grund: ") + Reason);
    return Result;
}
