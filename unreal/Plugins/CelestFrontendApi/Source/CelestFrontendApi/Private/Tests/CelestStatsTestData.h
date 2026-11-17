#pragma once
inline FString CelestStatsFixture()
{
    return TEXT(R"({"version":2,"classKey":"hunter","baseLevel":1,"maximumLevel":200,"neededExperience":6,"conversions":[{"attribute":"vitality","target":"maxHealth","factor":30},{"attribute":"agility","target":"attackSpeed","factor":0.0006}],"growth":[{"key":"vitality","perLevel":1}],"notices":["Basis offen"],"baseValues":[{"key":"maxHealth","label":"HP","value":200,"known":true,"attribute":false},{"key":"maxMana","label":"Mana","value":100,"known":true,"attribute":false},{"key":"attackSpeed","label":"Speed","value":1,"known":true,"attribute":false}],"baseAttributes":[{"key":"vitality","label":"Vita","value":0,"known":false,"attribute":true},{"key":"agility","label":"Agility","value":0,"known":false,"attribute":true}]})");
}
