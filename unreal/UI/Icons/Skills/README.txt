Skill placeholder artwork supplied by the user on 2026-10-25.

skill_p.png: red physical-style artwork
skill_m.png: blue magical-style artwork

Both are intentionally mixed as placeholders. Assignment by skill number is visual
only and must not determine damage classification, stats, learning or effects.

ImportSkillVisuals.py imports these into /Game/UI/Icons/Skills and creates the
procedural translucent User Interface material /Game/UI/Materials/M_UI_SkillGlow.
Its Tint and Strength parameters are controlled by CelestSkillNodeWidget.
Original source images remain intact. Runtime texture size is limited to 512.

The tree connections are a layout draft, not prerequisites. Effect preview runs
an energy pulse along them without learning, spending SP or changing the database.
