// Individual strokes traced from the supplied 720x657 marker reference.
// Coordinates are reference pixels, not font characters or repeated glyphs.
float2 ref=float2(q.x*330+374,316-q.y*330);
float runeDistance=1000;
// Upper left: angular double-hook.
runeDistance=min(runeDistance,n.segment(ref,float2(232.674,194.610),float2(223.105,173.887)));
runeDistance=min(runeDistance,n.segment(ref,float2(223.105,173.887),float2(241.973,162.183)));
runeDistance=min(runeDistance,n.segment(ref,float2(241.973,162.183),float2(244.053,175.361)));
runeDistance=min(runeDistance,n.segment(ref,float2(244.053,175.361),float2(229.456,183.356)));
runeDistance=min(runeDistance,n.segment(ref,float2(233.081,174.589),float2(249.898,177.778)));
runeDistance=min(runeDistance,n.segment(ref,float2(249.898,177.778),float2(241.286,186.194)));
// Upper-left fork.
runeDistance=min(runeDistance,n.segment(ref,float2(289.970,124.264),float2(293.015,135.565)));
runeDistance=min(runeDistance,n.segment(ref,float2(293.015,135.565),float2(289.086,146.269)));
runeDistance=min(runeDistance,n.segment(ref,float2(293.015,135.565),float2(309.868,138.014)));
// Upper-right folded zigzag.
runeDistance=min(runeDistance,n.segment(ref,float2(438.618,147.398),float2(448.613,126.902)));
runeDistance=min(runeDistance,n.segment(ref,float2(448.613,126.902),float2(459.222,128.757)));
runeDistance=min(runeDistance,n.segment(ref,float2(459.222,128.757),float2(450.260,134.730)));
runeDistance=min(runeDistance,n.segment(ref,float2(450.260,134.730),float2(439.445,131.896)));
runeDistance=min(runeDistance,n.segment(ref,float2(441.864,138.540),float2(453.864,142.147)));
// Upper-right crossed knot.
runeDistance=min(runeDistance,n.segment(ref,float2(505.322,166.658),float2(519.846,175.549)));
runeDistance=min(runeDistance,n.segment(ref,float2(519.846,175.549),float2(518.025,189.995)));
runeDistance=min(runeDistance,n.segment(ref,float2(499.775,176.619),float2(522.811,175.092)));
runeDistance=min(runeDistance,n.segment(ref,float2(510.345,186.120),float2(519.846,175.549)));
runeDistance=min(runeDistance,n.segment(ref,float2(505.322,166.658),float2(499.775,176.619)));
// Right fork.
runeDistance=min(runeDistance,n.segment(ref,float2(543.926,232.937),float2(550.578,243.024)));
runeDistance=min(runeDistance,n.segment(ref,float2(550.578,243.024),float2(547.040,252.693)));
runeDistance=min(runeDistance,n.segment(ref,float2(550.578,243.024),float2(561.964,238.193)));
// Lower-right open double angle.
runeDistance=min(runeDistance,n.segment(ref,float2(533.675,404.614),float2(530.002,417.243)));
runeDistance=min(runeDistance,n.segment(ref,float2(530.002,417.243),float2(548.191,424.671)));
runeDistance=min(runeDistance,n.segment(ref,float2(548.191,424.671),float2(554.708,413.423)));
runeDistance=min(runeDistance,n.segment(ref,float2(534.878,410.823),float2(544.403,415.097)));
runeDistance=min(runeDistance,n.segment(ref,float2(544.403,415.097),float2(548.938,403.589)));
// Bottom-right linked lozenge.
runeDistance=min(runeDistance,n.segment(ref,float2(458.107,485.677),float2(472.396,475.054)));
runeDistance=min(runeDistance,n.segment(ref,float2(472.396,475.054),float2(482.138,484.958)));
runeDistance=min(runeDistance,n.segment(ref,float2(482.138,484.958),float2(467.850,495.581)));
runeDistance=min(runeDistance,n.segment(ref,float2(467.850,495.581),float2(458.107,485.677)));
runeDistance=min(runeDistance,n.segment(ref,float2(471.786,481.107),float2(486.430,476.798)));
// Bottom-left twin lozenge.
runeDistance=min(runeDistance,n.segment(ref,float2(261.073,482.714),float2(271.030,473.722)));
runeDistance=min(runeDistance,n.segment(ref,float2(271.030,473.722),float2(284.037,479.450)));
runeDistance=min(runeDistance,n.segment(ref,float2(284.037,479.450),float2(274.080,488.442)));
runeDistance=min(runeDistance,n.segment(ref,float2(274.080,488.442),float2(261.073,482.714)));
runeDistance=min(runeDistance,n.segment(ref,float2(274.080,488.442),float2(288.051,493.903)));
runeDistance=min(runeDistance,n.segment(ref,float2(288.051,493.903),float2(291.156,482.662)));
runeDistance=min(runeDistance,n.segment(ref,float2(291.156,482.662),float2(278.417,477.897)));
// Left lower bridged hooks.
runeDistance=min(runeDistance,n.segment(ref,float2(193.274,408.519),float2(202.013,417.042)));
runeDistance=min(runeDistance,n.segment(ref,float2(202.013,417.042),float2(202.281,429.204)));
runeDistance=min(runeDistance,n.segment(ref,float2(208.489,397.496),float2(215.448,407.373)));
runeDistance=min(runeDistance,n.segment(ref,float2(215.448,407.373),float2(216.141,416.402)));
runeDistance=min(runeDistance,n.segment(ref,float2(202.013,417.042),float2(214.466,407.559)));
// Left upper three-pronged angle.
runeDistance=min(runeDistance,n.segment(ref,float2(183.740,236.084),float2(183.683,244.147)));
runeDistance=min(runeDistance,n.segment(ref,float2(183.683,244.147),float2(201.864,251.593)));
runeDistance=min(runeDistance,n.segment(ref,float2(201.864,251.593),float2(204.895,243.924)));
runeDistance=min(runeDistance,n.segment(ref,float2(193.334,247.440),float2(198.274,232.962)));
float marks=1-smoothstep(.7,2.1,runeDistance);
