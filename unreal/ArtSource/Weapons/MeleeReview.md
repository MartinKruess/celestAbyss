# Testwaffen und Klassenzuordnung

Die folgenden Modelle sind als Vorabversionen für Spieltests vorgesehen.

| Klasse | Testmodell | Zuordnung |
| --- | --- | --- |
| Gladiator | `SM_Melee_Handaxe` | Dasselbe Modell einmal rechts und einmal links. |
| Schurke | `SM_Melee_Dagger` | Dasselbe Modell einmal rechts und einmal links. |
| Druide | `SM_Melee_ArcaneGreatmace` | Zweihandstreitkolben. |
| Schamane | `SM_Melee_ArcaneMace` | Einhandstreitkolben als bevorzugter Testkandidat. Die endgültige Wahl zwischen Ein- und Zweihand bleibt offen. |
| Magierklassen | `SM_Melee_MageStaff` | Ein gemeinsames Stabmodell. |

Die Vergleichsmap liegt im Unreal-Vorschauprojekt unter `/Game/Combat/Weapons/MeleeReview/L_ClassWeaponReview`.

## Kandidaten aus Weapon_Pack – 22. November 2026

- `SK_Dagger_1` und `SK_Dagger_2` ergänzen den eigenen `SM_Melee_Dagger` als zwei weitere Modelle für spätere Dolchränge.
- `SK_Sword` kommt wegen der Grifflänge als Zweihandschwert neben dem eigenen Abenteurerschwert infrage.
- `SK_GreatHammer` und `SK_Mace` bleiben als mögliche Gegnerwaffen verfügbar. `SK_Shield` ist ein möglicher Schild für die Stadtwache.

Die Auswahl betrifft das Aussehen. Die konkreten Rangzuordnungen sind offen.

Beim Schurken (`villian`) liegen die vier Laufzeitclips unter `/Game/Combat/Animations/Rogue/Stances`. Stadt und außerhalb zeigen die verstauten Dolche. Ein ausgewähltes Ziel aktiviert Annäherung, eine laufende Kampfaktion Kampfbereit. Beim Laufen bleiben die Bewegungsanimationen aktiv. Die Befestigungen stammen aus `L_RogueFourStances`. Für Kampfbereit ist Frame 0 von `LS_Rogue_Dolche_Kampfbereit` die bearbeitbare Vorlage. Pose 3 bleibt für den späteren optischen Feinschliff vorgemerkt.
