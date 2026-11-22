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

## Waffensammlung

Die sechs ausgewählten Modelle aus `Weapon_Pack` liegen als Static Meshes unter
`/Game/Combat/Weapons/Collection`. Zwei Materialien und sechs Texturen liegen
in den Unterordnern `Materials` und `Textures`. Die Modelle sind reine
Ausrüstungskandidaten. Ränge, Werte und Laufzeitzuordnungen sind offen.

| Modell | Vorgemerkter Einsatz |
| --- | --- |
| `SM_Dagger_1`, `SM_Dagger_2` | Zwei zusätzliche Dolchmodelle neben dem eigenen `SM_Melee_Dagger`. |
| `SM_Sword` | Zweihandschwert-Kandidat neben dem eigenen Abenteurerschwert. |
| `SM_GreatHammer`, `SM_Mace` | Mögliche Gegnerwaffen. |
| `SM_Shield` | Möglicher Schild für die Stadtwache. |

Das Originalpaket liegt außerhalb des Repos unter
`E:/CelestAbyss_UE/AssetArchive/Weapon_Pack/Content/Weapon_Pack`.
Für eine spätere Sichtung im separaten Unreal-Projekt bleibt dort die
ursprüngliche Ordnerstruktur mit Skeletten und Physics Assets erhalten.

Beim Schurken (`villian`) liegen die vier Laufzeitclips unter `/Game/Combat/Animations/Rogue/Stances`. Stadt und außerhalb zeigen die verstauten Dolche. Ein ausgewähltes Ziel aktiviert Annäherung, eine laufende Kampfaktion Kampfbereit. Beim Laufen bleiben die Bewegungsanimationen aktiv. Die Befestigungen stammen aus `L_RogueFourStances`. Für Kampfbereit ist Frame 0 von `LS_Rogue_Dolche_Kampfbereit` die bearbeitbare Vorlage. Pose 3 bleibt für den späteren optischen Feinschliff vorgemerkt.
