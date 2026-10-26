#include "CelestFrontendProtocol.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestSessionContractTest, "Celest.FrontendApi.SessionContract", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCelestSessionContractTest::RunTest(const FString& Parameters)
{
    // Synthetic credentials, never a live account or server request.
    const FString Reply = TEXT(R"({"token":"synthetic-access","tokenType":"Bearer","expiresIn":900,"refreshToken":"synthetic-refresh","refreshExpiresAt":"2035-01-01T00:00:00.000Z","userData":{"_id":"account-fixture","username":"tester","language":"de","maxChars":6}})");
    FCelestSessionPayload Payload;
    TestTrue(TEXT("Current login response accepted without legacy isOnline/isBanned fields"), CelestFrontendProtocol::ParseSession(Reply, true, Payload));
    TestEqual(TEXT("Account name parsed"), Payload.Account.Username, FString(TEXT("tester")));
    TestEqual(TEXT("Character limit parsed"), Payload.Account.MaxCharacters, 6);
    TestFalse(TEXT("Legacy token-only reply rejected"), CelestFrontendProtocol::ParseSession(TEXT("{\"token\":\"legacy\"}"), true, Payload));
    TestFalse(TEXT("HTML response rejected"), CelestFrontendProtocol::ParseSession(TEXT("<html>bad gateway</html>"), true, Payload));
    const FString NoAccount = TEXT(R"({"token":"synthetic-access","tokenType":"Bearer","expiresIn":900,"refreshToken":"rotated-refresh","refreshExpiresAt":"2035-01-01T00:00:00Z"})");
    TestTrue(TEXT("Refresh has no userData"), CelestFrontendProtocol::ParseSession(NoAccount, false, Payload));
    TestEqual(TEXT("Rotated refresh token retained"), Payload.RefreshToken, FString(TEXT("rotated-refresh")));
    TestFalse(TEXT("Login requires userData"), CelestFrontendProtocol::ParseSession(NoAccount, true, Payload));
    TestFalse(TEXT("Nonpositive expiry rejected"), CelestFrontendProtocol::ParseSession(NoAccount.Replace(TEXT("900"), TEXT("0")), false, Payload));
    TestFalse(TEXT("Header line injection rejected"), CelestFrontendProtocol::ParseSession(NoAccount.Replace(TEXT("synthetic-access"), TEXT("bad\\r\\nheader")), false, Payload));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestFrontendErrorsTest, "Celest.FrontendApi.ErrorsAndConfiguration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCelestFrontendErrorsTest::RunTest(const FString& Parameters)
{
    const FCelestFrontendError Invalid = CelestFrontendProtocol::ParseHttpError(401, TEXT("{\"error\":\"INVALID_CREDENTIALS\"}"));
    TestEqual(TEXT("Backend code preserved"), Invalid.Code, FString(TEXT("INVALID_CREDENTIALS")));
    TestEqual(TEXT("HTTP status preserved"), Invalid.HttpStatus, 401);
    TestEqual(TEXT("HTML never exposed as UI code"), CelestFrontendProtocol::ParseHttpError(502, TEXT("<html>proxy</html>")).Code, FString(TEXT("HTTP_ERROR")));
    TestEqual(TEXT("Arbitrary error text never exposed as UI code"), CelestFrontendProtocol::ParseHttpError(500, TEXT("{\"error\":\"secret details\"}")).Code, FString(TEXT("HTTP_ERROR")));
    FString Normalized;
    TestTrue(TEXT("Local URL valid"), CelestFrontendProtocol::NormalizeBaseUrl(TEXT(" http://127.0.0.1:5600/ "), Normalized));
    TestEqual(TEXT("Trailing slash removed"), Normalized, FString(TEXT("http://127.0.0.1:5600")));
    TestFalse(TEXT("Embedded credentials rejected"), CelestFrontendProtocol::NormalizeBaseUrl(TEXT("https://user:password@example.com"), Normalized));
    TestFalse(TEXT("Query in base URL rejected"), CelestFrontendProtocol::NormalizeBaseUrl(TEXT("https://example.com?token=value"), Normalized));
    TestFalse(TEXT("Missing host rejected"), CelestFrontendProtocol::NormalizeBaseUrl(TEXT("http:///"), Normalized));
    return true;
}
#endif
