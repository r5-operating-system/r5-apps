/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The levels of Abombniball. Made by make-levels.py: change that file.
 */


#include "AbombLevels.h"


const AbombLevel kAbombLevels[kAbombLevelCount] = {
	// 1: plain
	{
		".........."
		".........."
		"..rrrrrr.."
		"..rgsggr.."
		"..rgbbgr.."
		"..rgbbgr.."
		"..rggggr.."
		"..rrrrrr.."
		".........."
		"..........",
		4, 3, 0, 3,
		{
			{ 4, 2, 18 }, { 7, 3, 17 }, { 5, 6, 18 }
		},
		"dluurrrrddlldd"
	},
	// 2: plus
	{
		"...gggg..."
		"...bbbb..."
		"...rrrr..."
		"sbrggggrbg"
		"gbrgbbgrbg"
		"gbrgbbgrbg"
		"gbrggggrbg"
		"...rrrr..."
		"...bbbb..."
		"...gggg...",
		0, 3, 0, 3,
		{
			{ 2, 5, 17 }, { 4, 5, 17 }, { 8, 3, 17 }
		},
		"rdddrurddruururrru"
	},
	// 3: bars
	{
		"gggggggggg"
		"gbbbbbbbbg"
		".........."
		"gbrggggrbg"
		"gbrgbbgrbg"
		".........."
		"gbrggsgrbg"
		"gbrrrrrrbg"
		".........."
		"gggggggggg",
		5, 6, 2, 3,
		{
			{ 9, 9, 17 }, { 3, 9, 17 }, { 2, 7, 17 }
		},
		"rrrrdDlllllllllUrr"
	},
	// 4: ring
	{
		"gggggggggg"
		"gbbbbbbbbg"
		"gbrrrr^rbg"
		"gbr....^bg"
		"gbr....rbg"
		"gbr....rbg"
		"gbr....rbg"
		"gbrr2<rsbg"
		"gbbbvbbbbg"
		"gggggg>^gg",
		7, 7, 0, 4,
		{
			{ 4, 9, 16 }, { 7, 8, 14 }, { 7, 2, 16 }, { 9, 1, 16 }
		},
		"lllrdrruuuuulurrrd"
	},
	// 5: square
	{
		".........."
		".bbbbbb.b."
		".brrrrrsb."
		".brggg.r.."
		".b.gbbgrb."
		".b.gbbgrb."
		"..rgggg.b."
		".b.rrrrrb."
		".bbbbbbbb."
		"..........",
		7, 2, 0, 4,
		{
			{ 2, 1, 16 }, { 4, 6, 16 }, { 5, 7, 16 }, { 8, 7, 16 }
		},
		"lllulldrddddruurddddrurdru"
	},
	// 6: islands
	{
		"ggg.gg.ggg"
		"gbb.bb.bbg"
		"gbr.rr.rbg"
		".........."
		"gbr.bb.rbg"
		"gbr.bb.rbg"
		".........."
		"gbr.rr.rbg"
		"gbb.bb.bbg"
		"ggg.gg.ggs",
		9, 9, 4, 4,
		{
			{ 8, 5, 15 }, { 9, 0, 15 }, { 4, 0, 15 }, { 5, 5, 15 }
		},
		"uuUuldluUrruuldlLulddrDldr"
	},
	// 7: diamond
	{
		"....gg...."
		"...bb.b..."
		"..rrrrr..."
		".b^gg.grb."
		"2brg.bgrbg"
		"2brvbb<rbg"
		".brggggrb."
		"..^rs>2<.."
		"...bbbb..."
		"....gg....",
		4, 7, 1, 5,
		{
			{ 6, 7, 15 }, { 5, 5, 14 }, { 2, 6, 15 }, { 0, 4, 14 },
			{ 2, 2, 15 }
		},
		"ddruuruulldlUdlludurur"
	},
	// 8: round
	{
		"...gggg..."
		"..b.2bbb.."
		"..r.r>rrb."
		"gbrggggrbg"
		"gb.gbbgrbs"
		"..rgb.g^.v"
		"gbr<>ggrb<"
		"..v.^rrr.."
		"..>bb.b..."
		"...g.gg...",
		9, 4, 0, 5,
		{
			{ 7, 4, 15 }, { 7, 1, 15 }, { 4, 2, 15 }, { 2, 6, 15 },
			{ 5, 6, 15 }
		},
		"dlululurullludddddlddru"
	},
	// 9: stairs
	{
		"gggg......"
		"gbbbb....."
		"v<rrr<...."
		"gbrgggg..."
		"..rgb..s.."
		"..rgb<gs<."
		"...g.ggrb<"
		".....rrr.^"
		".......bbg"
		"......gggg",
		7, 4, 1, 5,
		{
			{ 8, 9, 14 }, { 8, 6, 13 }, { 3, 5, 15 }, { 5, 3, 14 },
			{ 1, 3, 14 }
		},
		"dddddrruuurlllluurrruLlr"
	},
	// 10: cross
	{
		"g........g"
		"gbb....bb."
		".brr..rr.."
		"..rgggg..."
		"...gbbg..."
		"...g......"
		"..r2gggr.."
		".b2r...r.."
		"gbb....bbs"
		".g......gg",
		9, 8, 2, 5,
		{
			{ 5, 6, 14 }, { 2, 8, 14 }, { 4, 4, 14 }, { 2, 3, 14 },
			{ 0, 1, 14 }
		},
		"lluulllldlldruuruurrrullllurLurL"
	},
	// 11: heart
	{
		".ggg...gg."
		"g..bsbbb>g"
		"..rrrr2r.g"
		"vbr<<gg^.g"
		">br.bbgrbg"
		".bv.b.grb."
		"..rggg...."
		"...rr.r..."
		"....bb...."
		"..........",
		4, 1, 2, 6,
		{
			{ 6, 1, 13 }, { 9, 1, 14 }, { 7, 4, 13 }, { 2, 3, 14 },
			{ 2, 6, 14 }, { 4, 5, 13 }
		},
		"dRlurddrurdddllllulLrdrdruu"
	},
	// 12: zigzag
	{
		"g22222sggg"
		".........g"
		"gbr<rrr<<<"
		"g........."
		"g>rg2<.rb."
		".........g"
		"gbrggggrbg"
		"g........."
		"gbbbbbbbbg"
		".........g",
		6, 0, 2, 5,
		{
			{ 0, 0, 14 }, { 9, 0, 15 }, { 4, 2, 14 }, { 2, 4, 15 },
			{ 6, 6, 14 }
		},
		"llllllrrrrrRrrddlllllddrrrrDrr"
	},
	// 13: hourglass
	{
		"ggg.s.gggg"
		"......>bv."
		".b..rr.r2."
		"..rg..g<.."
		"....b.g..."
		"...g.bv..."
		"..rg.ggr.."
		".b2<rrr>v."
		"2b<bbbbb<."
		"2ggg.gg>gg",
		4, 0, 2, 6,
		{
			{ 8, 2, 12 }, { 6, 4, 13 }, { 7, 8, 13 }, { 5, 7, 13 },
			{ 1, 8, 13 }, { 1, 9, 12 }
		},
		"RdruldddrddLuullluddldudr"
	},
	// 14: checks
	{
		"gg..gv...."
		"g...bb..bg"
		"..rrr2r..."
		"..rgggg..."
		"...gs2grbg"
		"gb.>22grbg"
		"..rgg^gr.."
		"..>>>rr..."
		"gb..bb...."
		"gg......gg",
		4, 4, 2, 6,
		{
			{ 9, 5, 13 }, { 4, 6, 14 }, { 5, 7, 13 }, { 5, 2, 13 },
			{ 5, 1, 13 }, { 2, 2, 13 }
		},
		"rrrrrdlllllldlldruluULruurddlllu"
	},
	// 15: full
	{
		".....g...g"
		".bb>bvb..."
		".brrsr.r.."
		"g2rgggg..g"
		">brv.vgrbg"
		"gb.gbvg..."
		"gb.vggg.b."
		"^..r.rr..."
		"^.bbbb...g"
		"ggggg.gg..",
		4, 2, 0, 6,
		{
			{ 2, 4, 13 }, { 1, 9, 14 }, { 1, 4, 13 }, { 2, 1, 13 },
			{ 6, 4, 13 }, { 4, 8, 14 }
		},
		"dlulddrdddllluuuulruurrrdrdlrdldl"
	},
	// 16: frame
	{
		"gggsgg<<gg"
		"g...bb...^"
		"g...rr...^"
		"...gg.g..g"
		">vrgbbgR<g"
		"gbrgb>gr2g"
		"g..gggg..g"
		"g...r....."
		"v...bb...g"
		"ggg>2.ggg.",
		3, 0, 2, 7,
		{
			{ 0, 2, 13 }, { 0, 7, 13 }, { 4, 9, 13 }, { 4, 5, 13 },
			{ 9, 5, 12 }, { 9, 0, 14 }, { 5, 1, 12 }
		},
		"rLllddDldddrrrluuuurrrrluuulld"
	},
	// 17: islands
	{
		"g...gg.ggg"
		"gbv.bb.bbg"
		"..s.>^.rbU"
		".........."
		"gb2.b..rbg"
		".br....rbg"
		".........."
		"vbr.rr.r.g"
		"gbb.b^.bbg"
		"ggg.gs.ggg",
		5, 9, 9, 7,
		{
			{ 2, 9, 12 }, { 1, 7, 12 }, { 2, 5, 11 }, { 5, 1, 14 },
			{ 7, 0, 10 }, { 8, 1, 12 }, { 9, 5, 12 }
		},
		"uldLdllUruUulRduUuuRlurRdRdlddlDrrd"
	},
	// 18: round
	{
		"....ggg..."
		"...bb<bb.."
		"...rrr.rb."
		"..r.g>g.^<"
		"...gbbg.bg"
		"..rg.^g.b."
		".br>Rg>r^."
		".br<r.r..."
		"...bsb2b.."
		"...2<<<...",
		4, 8, 4, 7,
		{
			{ 3, 9, 12 }, { 2, 7, 12 }, { 7, 6, 12 }, { 9, 4, 10 },
			{ 4, 1, 13 }, { 4, 3, 12 }, { 5, 4, 12 }
		},
		"RlrdRuulurrrurulullurDLrdrddl"
	},
	// 19: bars
	{
		".ggggvgg<2"
		"gbbbb<b>b2"
		".........."
		"gbrgg>gr.."
		"g22<.b<rb."
		".........."
		".bsggggrbg"
		"..>rrrrr.."
		".........."
		"..ggg...gg",
		2, 6, 3, 8,
		{
			{ 5, 7, 12 }, { 8, 4, 11 }, { 1, 4, 12 }, { 2, 3, 12 },
			{ 6, 1, 11 }, { 7, 0, 13 }, { 4, 1, 10 }, { 1, 0, 12 }
		},
		"durdrrrurUllLluldrrurrrUrrudulllluldlu"
	},
	// 20: diamond
	{
		".........."
		"....b....."
		"..r2<2>L.."
		"..rgggs22."
		"vbr>bv.r^."
		"2brgbb..b."
		".brgg<gr^."
		"..r.>r^..."
		"...b.>^..."
		"..........",
		6, 3, 2, 8,
		{
			{ 3, 2, 12 }, { 4, 4, 9 }, { 5, 7, 11 }, { 7, 6, 10 },
			{ 8, 3, 9 }, { 2, 2, 12 }, { 0, 5, 10 }, { 3, 6, 11 }
		},
		"rurlddrduDdrrudlLlulddllurdrr"
	},
	// 21: checks
	{
		"g...gg...."
		".b..2<..b."
		"..v2rrrv.."
		"..rgg<gr.."
		"gbrUbbgrb."
		"gb2>>2g>^."
		"..2gggg..."
		"..srrr...."
		"g...bb...."
		"....gg..gg",
		2, 7, 1, 8,
		{
			{ 4, 7, 11 }, { 5, 6, 11 }, { 6, 4, 11 }, { 4, 3, 11 },
			{ 1, 4, 11 }, { 5, 4, 12 }, { 5, 2, 10 }, { 5, 0, 11 }
		},
		"uudrdrddruuuurrllUrllluldlldrrrullrrurur"
	},
	// 22: square
	{
		".........."
		".vbbb<bbb."
		".v>rrr.r.."
		".>rvgggrb."
		".br2>bg.b."
		".b<2R.g.b."
		"...R.gg>b."
		"...rrvr..."
		"...b<2s..."
		"..........",
		6, 8, 3, 8,
		{
			{ 3, 8, 12 }, { 6, 6, 9 }, { 7, 2, 11 }, { 5, 4, 11 },
			{ 2, 1, 11 }, { 3, 2, 11 }, { 1, 5, 11 }, { 6, 5, 11 }
		},
		"uLruluurruuuluulDdLuuulllurdldlurrdr"
	},
	// 23: ring
	{
		"gg>2gg.ggg"
		"gbbbb^bbb."
		"^.rrrrr^b."
		"g.v.....^."
		"^vr....222"
		"^bv....2bg"
		"g<r....^.g"
		".......s.^"
		"....b..b.g"
		"g.g....gg^",
		7, 7, 2, 9,
		{
			{ 9, 8, 9 }, { 7, 5, 10 }, { 8, 4, 8 }, { 6, 2, 11 },
			{ 4, 2, 10 }, { 1, 5, 10 }, { 0, 3, 10 }, { 1, 0, 8 },
			{ 1, 1, 10 }
		},
		"ddrruuuLDrlurrlulldlulddlldlrluuurrldll"
	},
	// 24: full
	{
		"g.gg......"
		"gbbbbb...."
		"g>rrvr.s.."
		"g2<Rg>vr.."
		"gb>gb.2v.."
		"g.rgbb2rb."
		"^.^<2ggr.."
		"g.r.rrr..."
		"^.....bb.."
		"gg<ggg<g..",
		7, 2, 5, 10,
		{
			{ 6, 5, 10 }, { 4, 7, 8 }, { 3, 0, 11 }, { 3, 1, 10 },
			{ 4, 3, 9 }, { 6, 7, 10 }, { 4, 9, 10 }, { 0, 7, 10 },
			{ 0, 2, 9 }, { 1, 4, 10 }
		},
		"DUldldlduluUUlLdrrrrrdllddddrdllllluuuuurdrd"
	}
};
