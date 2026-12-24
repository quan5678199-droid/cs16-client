/*
cs2hud.cpp - HUD kieu CS2 (mod)

Bo cuc (theo anh mau da duyet):
  - giua tren : dong ho, diem CT | T, so nguoi con song
  - giua duoi : giap | mau (gach chan = thanh mau) | huy hieu doi + the giet trong round | dan (thanh nho vo dan) | du tru
  - duoi trai : tien, "+$N" khi duoc cong tien
  - phai      : cot vu khi 5 o co dinh (de dat nut cam ung len tren)
  - tren phai : killfeed (ve trong death.cpp bang cac ham tien ich o day)
Mau HUD theo doi: CT xanh nhat, T vang dong.
Font: Barlow Semi Condensed (SIL OFL 1.1), atlas tao boi tools/hud/make_font.py.
*/
#include "hud.h"
#include "cl_util.h"
#include "draw_util.h"
#include "triangleapi.h"
#include "com_model.h"
#include "cs2hud_font.h"
#include "ammohistory.h"

#include <string.h>
#include <stdio.h>

#define CS2_ICON_TEX_W 512
#define CS2_ICON_CELL  64

#define CS2_RED_R 236
#define CS2_RED_G 72
#define CS2_RED_B 60

#define CS2_CT_BG_R 38
#define CS2_CT_BG_G 84
#define CS2_CT_BG_B 140
#define CS2_T_BG_R 150
#define CS2_T_BG_G 108
#define CS2_T_BG_B 38

// --------------------------------------------------------------------------
// thong tin vu khi: ten hien thi + bang dan toi da (client khong biet iMaxClip)
// --------------------------------------------------------------------------
struct cs2weapon_t { const char *cls; const char *name; int maxclip; };

static const cs2weapon_t g_CS2Weapons[] =
{
	{ "weapon_p228", "P228", 13 },          { "weapon_scout", "SSG 08", 10 },
	{ "weapon_hegrenade", "HE", -1 },       { "weapon_xm1014", "XM1014", 7 },
	{ "weapon_c4", "C4", -1 },              { "weapon_mac10", "MAC-10", 30 },
	{ "weapon_aug", "AUG", 30 },            { "weapon_smokegrenade", "Smoke", -1 },
	{ "weapon_elite", "Dual Berettas", 30 },{ "weapon_fiveseven", "Five-SeveN", 20 },
	{ "weapon_ump45", "UMP-45", 25 },       { "weapon_sg550", "SG 550", 30 },
	{ "weapon_galil", "Galil AR", 35 },     { "weapon_famas", "FAMAS", 25 },
	{ "weapon_usp", "USP-S", 12 },          { "weapon_glock18", "Glock-18", 20 },
	{ "weapon_awp", "AWP", 10 },            { "weapon_mp5navy", "MP5", 30 },
	{ "weapon_m249", "M249", 100 },         { "weapon_m3", "Nova", 8 },
	{ "weapon_m4a1", "M4A1-S", 30 },        { "weapon_tmp", "TMP", 30 },
	{ "weapon_g3sg1", "G3SG1", 20 },        { "weapon_flashbang", "Flash", -1 },
	{ "weapon_deagle", "Desert Eagle", 7 }, { "weapon_sg552", "SG 553", 30 },
	{ "weapon_ak47", "AK-47", 30 },         { "weapon_knife", "Knife", -1 },
	{ "weapon_p90", "P90", 50 },            { "weapon_shield", "Shield", -1 },
};

static const cs2weapon_t *CS2_WeaponInfo( const WEAPON *pw )
{
	if( !pw )
		return NULL;

	for( size_t i = 0; i < sizeof( g_CS2Weapons ) / sizeof( g_CS2Weapons[0] ); i++ )
	{
		if( !strcmp( pw->szName, g_CS2Weapons[i].cls ))
			return &g_CS2Weapons[i];
	}

	return NULL;
}

// --------------------------------------------------------------------------

int CHudCS2::Init( void )
{
	m_pEnable = CVAR_CREATE( "hud_cs2", "1", FCVAR_ARCHIVE );
	m_pScale = CVAR_CREATE( "hud_cs2_scale", "1.25", FCVAR_ARCHIVE );
	m_pWpn = CVAR_CREATE( "hud_cs2_wpn", "1", FCVAR_ARCHIVE );
	m_pWpnScale = CVAR_CREATE( "hud_cs2_wpn_scale", "1", FCVAR_ARCHIVE );
	m_pWpnX = CVAR_CREATE( "hud_cs2_wpn_x", "0", FCVAR_ARCHIVE );
	m_pWpnY = CVAR_CREATE( "hud_cs2_wpn_y", "0", FCVAR_ARCHIVE );

	m_iFontTex = m_iIconTex = 0;
	m_flUnit = 1.0f;
	m_iRoundKills = 0;
	m_iLastMoney = -1;
	m_iMoneyDelta = 0;
	m_flMoneyDeltaTime = 0;
	m_iFlags = HUD_DRAW;

	gHUD.AddHudElem( this );
	return 1;
}

int CHudCS2::VidInit( void )
{
	m_iFontTex = gRenderAPI.GL_LoadTexture( "gfx/cs2hud/font.tga", NULL, 0, TF_CLAMP );
	m_iIconTex = gRenderAPI.GL_LoadTexture( "gfx/cs2hud/icons.tga", NULL, 0, TF_CLAMP );

	if( !m_iFontTex || !m_iIconTex )
		gEngfuncs.Con_Printf( "[hud_cs2] khong tai duoc gfx/cs2hud/*.tga, dung HUD cu\n" );

	return 1;
}

// goi khi hoi sinh (ResetHUD) -> bat dau dem lai so mang trong round
void CHudCS2::Reset( void )
{
	m_iRoundKills = 0;
}

bool CHudCS2::Enabled( void ) const
{
	return m_pEnable && m_pEnable->value != 0.0f && m_iFontTex && m_iIconTex;
}

CHudCS2::teamcolor_t CHudCS2::TeamAccent( int team )
{
	teamcolor_t c;
	if( team == TEAM_TERRORIST )
		c.r = 236, c.g = 190, c.b = 86;   // vang dong
	else
		c.r = 132, c.g = 186, c.b = 245;  // xanh nhat (CT, khan gia)
	return c;
}

int CHudCS2::LocalTeam( void ) const
{
	int me = gHUD.m_Scoreboard.m_iPlayerNum;
	if( me >= 1 && me <= MAX_PLAYERS )
		return g_PlayerExtraInfo[me].teamnumber;
	return 0;
}

// --------------------------------------------------------------------------
// tien ich ve
// --------------------------------------------------------------------------

void CHudCS2::BeginTextured( int texture )
{
	gEngfuncs.pTriAPI->RenderMode( kRenderTransAlpha );
	gEngfuncs.pTriAPI->CullFace( TRI_NONE );
	gRenderAPI.GL_SelectTexture( 0 );
	gRenderAPI.GL_Bind( 0, texture );
}

static void CS2_Quad( float x1, float y1, float x2, float y2, float s1, float t1, float s2, float t2 )
{
	gEngfuncs.pTriAPI->Begin( TRI_QUADS );
	gEngfuncs.pTriAPI->TexCoord2f( s1, t1 );
	gEngfuncs.pTriAPI->Vertex3f( x1, y1, 0 );
	gEngfuncs.pTriAPI->TexCoord2f( s1, t2 );
	gEngfuncs.pTriAPI->Vertex3f( x1, y2, 0 );
	gEngfuncs.pTriAPI->TexCoord2f( s2, t2 );
	gEngfuncs.pTriAPI->Vertex3f( x2, y2, 0 );
	gEngfuncs.pTriAPI->TexCoord2f( s2, t1 );
	gEngfuncs.pTriAPI->Vertex3f( x2, y1, 0 );
	gEngfuncs.pTriAPI->End();
}

// height = chieu cao chu so (px). y = dinh chu so.
float CHudCS2::TextWidth( float height, const char *str ) const
{
	float scale = height / (float)( CS2FONT_DIGIT_BOTTOM - CS2FONT_DIGIT_TOP );
	float w = 0;

	for( ; *str; str++ )
	{
		int c = (unsigned char)*str;
		if( c < 32 || c > 126 ) c = '?';
		w += g_CS2Glyphs[c - 32].adv * scale;
	}

	return w;
}

float CHudCS2::DrawText( float x, float y, float height, const char *str, int r, int g, int b )
{
	float scale = height / (float)( CS2FONT_DIGIT_BOTTOM - CS2FONT_DIGIT_TOP );
	float top = y - CS2FONT_DIGIT_TOP * scale;
	float cw = CS2FONT_CELL_W * scale, ch = CS2FONT_CELL_H * scale;

	BeginTextured( m_iFontTex );
	gEngfuncs.pTriAPI->Color4f( r / 255.0f, g / 255.0f, b / 255.0f, 1.0f );

	for( ; *str; str++ )
	{
		int c = (unsigned char)*str;
		if( c < 32 || c > 126 ) c = '?';

		const cs2glyph_t &gl = g_CS2Glyphs[c - 32];

		if( c != ' ' )
		{
			float x1 = x - gl.ox * scale;
			CS2_Quad( x1, top, x1 + cw, top + ch,
				gl.x / (float)CS2FONT_TEX_W, gl.y / (float)CS2FONT_TEX_H,
				( gl.x + CS2FONT_CELL_W ) / (float)CS2FONT_TEX_W, ( gl.y + CS2FONT_CELL_H ) / (float)CS2FONT_TEX_H );
		}

		x += gl.adv * scale;
	}

	gEngfuncs.pTriAPI->RenderMode( kRenderNormal );
	return x;
}

// chu co bong mo de doc tren nen sang
float CHudCS2::DrawTextShadow( float x, float y, float height, const char *str, int r, int g, int b )
{
	float o = height * 0.06f;
	if( o < 1.0f ) o = 1.0f;
	DrawText( x + o, y + o, height, str, 14, 12, 10 );
	return DrawText( x, y, height, str, r, g, b );
}

void CHudCS2::DrawIcon( int icon, float x, float y, float size, int r, int g, int b )
{
	if( icon < 0 || icon >= ICON_COUNT )
		return;

	BeginTextured( m_iIconTex );
	gEngfuncs.pTriAPI->Color4f( r / 255.0f, g / 255.0f, b / 255.0f, 1.0f );

	float s1 = icon * CS2_ICON_CELL / (float)CS2_ICON_TEX_W;
	float s2 = ( icon + 1 ) * CS2_ICON_CELL / (float)CS2_ICON_TEX_W;
	CS2_Quad( x, y, x + size, y + size, s1, 0.0f, s2, 1.0f );

	gEngfuncs.pTriAPI->RenderMode( kRenderNormal );
}

// ve 1 khung trong sprite HUD (kieu cong mau) voi chieu cao h, tra ve chieu rong
float CHudCS2::DrawSprite( HSPRITE spr, const wrect_t &rc, float x, float y, float h, int r, int g, int b, bool measureOnly )
{
	int rw = rc.right - rc.left, rh = rc.bottom - rc.top;
	if( !spr || rw <= 0 || rh <= 0 )
		return 0;

	float w = h * rw / (float)rh;
	if( measureOnly )
		return w;

	const struct model_s *m = gEngfuncs.GetSpritePointer( spr );
	int sw = SPR_Width( spr, 0 ), sh = SPR_Height( spr, 0 );
	if( !m || sw <= 0 || sh <= 0 )
		return w;

	gEngfuncs.pTriAPI->SpriteTexture( (struct model_s *)m, 0 );
	gEngfuncs.pTriAPI->RenderMode( kRenderTransAdd );
	gEngfuncs.pTriAPI->CullFace( TRI_NONE );
	gEngfuncs.pTriAPI->Color4f( r / 255.0f, g / 255.0f, b / 255.0f, 1.0f );

	CS2_Quad( x, y, x + w, y + h,
		( rc.left + 0.5f ) / sw, ( rc.top + 0.5f ) / sh, ( rc.right - 0.5f ) / sw, ( rc.bottom - 0.5f ) / sh );

	gEngfuncs.pTriAPI->RenderMode( kRenderNormal );
	return w;
}

// hinh chu nhat ban trong suot (engine ve theo toa do HUD -> doi tu pixel that)
void CHudCS2::FillRect( float x, float y, float w, float h, int r, int g, int b, int a )
{
	if( a <= 0 || w <= 0 || h <= 0 )
		return;

	float s = gHUD.m_flScale > 0 ? gHUD.m_flScale : 1.0f;
	int x1 = (int)( x / s + 0.5f ), y1 = (int)( y / s + 0.5f );
	int x2 = (int)( ( x + w ) / s + 0.5f ), y2 = (int)( ( y + h ) / s + 0.5f );

	if( x2 <= x1 ) x2 = x1 + 1;
	if( y2 <= y1 ) y2 = y1 + 1;

	FillRGBABlend( x1, y1, x2 - x1, y2 - y1, r, g, b, a > 255 ? 255 : a );
}

void CHudCS2::Outline( float x, float y, float w, float h, float t, int r, int g, int b, int a )
{
	FillRect( x, y, w, t, r, g, b, a );
	FillRect( x, y + h - t, w, t, r, g, b, a );
	FillRect( x, y + t, t, h - 2 * t, r, g, b, a );
	FillRect( x + w - t, y + t, t, h - 2 * t, r, g, b, a );
}

// duong ke mo dan, bat dau o xStart, dai len, di ve trai (toLeft) hoac phai
void CHudCS2::FillLineFade( float xStart, float y, float len, float h, int r, int g, int b, int a, bool toLeft )
{
	const int steps = 32;
	float sw = len / steps;

	for( int i = 0; i < steps; i++ )
	{
		float k = 1.0f - (float)i / steps;
		float x = toLeft ? xStart - ( i + 1 ) * sw : xStart + i * sw;
		FillRect( x, y, sw + 0.5f, h, r, g, b, (int)( a * k ));
	}
}

// --------------------------------------------------------------------------
// ve
// --------------------------------------------------------------------------

int CHudCS2::Draw( float flTime )
{
	if( !Enabled( ))
		return 1;

	float scale = m_pScale->value;
	if( scale < 0.5f ) scale = 0.5f;
	if( scale > 2.5f ) scale = 2.5f;
	m_flUnit = TrueHeight / 1080.0f * scale;

	if( gHUD.m_iHideHUDDisplay & HIDEHUD_ALL )
		return 1;

	// dong ho + diem van hien khi dang xem nguoi khac
	if( !( gHUD.m_iHideHUDDisplay & HIDEHUD_TIMER ))
		DrawTopBar();

	if( !( gHUD.m_iWeaponBits & ( 1 << WEAPON_SUIT )) || gEngfuncs.IsSpectateOnly() || g_iUser1 )
		return 1;

	DrawBottomCenter();

	if( !( gHUD.m_iHideHUDDisplay & HIDEHUD_MONEY ))
		DrawMoney( flTime );

	if( m_pWpn->value != 0.0f && !( gHUD.m_iHideHUDDisplay & HIDEHUD_WEAPONS ))
		DrawWeaponColumn();

	return 1;
}

// ---------------- giua duoi ----------------
void CHudCS2::DrawBottomCenter( void )
{
	const float u = m_flUnit;
	const float cx = TrueWidth * 0.5f;
	const float cy = TrueHeight - 58 * u;  // duong ke ngang / tam huy hieu
	const float er = 32 * u;               // ban kinh huy hieu
	const float bigH = 34 * u;             // chieu cao chu so lon
	const float midH = 20 * u;             // so nho (giap, du tru)
	const int team = LocalTeam();
	const teamcolor_t acc = TeamAccent( team );
	const int tr = 236, tg = 242, tb = 250; // chu phu
	char buf[16];

	// duong ke + huy hieu
	FillLineFade( cx - er - 6 * u, cy - 1 * u, 330 * u, 2 * u, acc.r, acc.g, acc.b, 190, true );
	FillLineFade( cx + er + 6 * u, cy - 1 * u, 330 * u, 2 * u, acc.r, acc.g, acc.b, 190, false );
	FillRect( cx - er * 0.72f, cy - er * 0.72f, er * 1.44f, er * 1.44f, 8, 8, 10, 120 );
	DrawIcon( team == TEAM_TERRORIST ? ICON_EMBLEM_T : ICON_EMBLEM_CT, cx - er, cy - er, er * 2, acc.r, acc.g, acc.b );

	// the giet trong round, xep tren huy hieu
	if( m_iRoundKills > 0 )
	{
		int n = m_iRoundKills > 8 ? 8 : m_iRoundKills;
		float cw = 14 * u, ch = 20 * u, gap = 4 * u;
		float total = n * cw + ( n - 1 ) * gap;
		float kx = cx - total * 0.5f, ky = cy - er - ch - 8 * u;

		for( int k = 0; k < n; k++, kx += cw + gap )
		{
			FillRect( kx, ky, cw, ch, acc.r, acc.g, acc.b, 235 );
			DrawIcon( ICON_SKULL, kx + 1 * u, ky + 4 * u, cw - 2 * u, 20, 18, 14 );
		}
	}

	// ---- mau + giap ----
	if( !( gHUD.m_iHideHUDDisplay & HIDEHUD_HEALTH ))
	{
		int health = gHUD.m_Health.m_iHealth;
		if( health < 0 ) health = 0;

		bool low = health <= 20;
		int r = low ? CS2_RED_R : acc.r, g = low ? CS2_RED_G : acc.g, b = low ? CS2_RED_B : acc.b;

		snprintf( buf, sizeof( buf ), "%d", health );
		float w = TextWidth( bigH, buf );
		float right = cx - 150 * u;
		float x = right - w;
		float y = cy - 4 * u - bigH;

		DrawTextShadow( x, y, bigH, buf, r, g, b );

		float frac = health > 100 ? 1.0f : health / 100.0f;
		FillRect( x, cy + 4 * u, w, 4 * u, r, g, b, 64 );
		FillRect( x, cy + 4 * u, w * frac, 4 * u, r, g, b, 255 );

		int armor = gHUD.m_Battery.GetArmor();
		if( armor > 0 )
		{
			snprintf( buf, sizeof( buf ), "%d", armor );
			float aw = TextWidth( midH, buf );
			float ax = x - 26 * u - aw;
			float iconS = 26 * u;

			DrawTextShadow( ax, cy - 8 * u - midH, midH, buf, tr, tg, tb );
			DrawIcon( gHUD.m_Battery.HasHelmet() ? ICON_ARMOR_HELMET : ICON_ARMOR,
				ax - iconS - 6 * u, cy - 8 * u - midH * 0.5f - iconS * 0.5f, iconS, tr, tg, tb );
		}
	}

	// ---- dan ----
	WEAPON *pw = gHUD.m_Ammo.GetCurrentWeapon();
	if( pw && pw->iAmmoType > 0 && !( gHUD.m_iHideHUDDisplay & HIDEHUD_WEAPONS ))
	{
		int reserve = gWR.CountAmmo( pw->iAmmoType );
		float x = cx + 150 * u;
		float y = cy - 4 * u - bigH;
		int r = acc.r, g = acc.g, b = acc.b;

		if( pw->iClip >= 0 )
		{
			const cs2weapon_t *info = CS2_WeaponInfo( pw );
			int maxclip = info && info->maxclip > 0 ? info->maxclip : 0;
			if( maxclip < pw->iClip ) maxclip = pw->iClip;

			// con <= 20% bang -> do
			if( maxclip > 0 && pw->iClip * 5 <= maxclip )
				r = CS2_RED_R, g = CS2_RED_G, b = CS2_RED_B;

			snprintf( buf, sizeof( buf ), "%d", pw->iClip );
			float cw = TextWidth( bigH, buf );
			DrawTextShadow( x, y, bigH, buf, r, g, b );

			// thanh nho duoi so dan, voi dan khi ban
			FillRect( x, cy + 4 * u, cw, 4 * u, r, g, b, 64 );
			if( maxclip > 0 )
				FillRect( x, cy + 4 * u, cw * pw->iClip / (float)maxclip, 4 * u, r, g, b, 255 );
			x += cw;

			// vach ngan + du tru
			x += 12 * u;
			FillRect( x, cy - 34 * u, 2 * u, 34 * u, tr, tg, tb, 140 );
			x += 12 * u;

			snprintf( buf, sizeof( buf ), "%d", reserve );
			x = DrawTextShadow( x, cy - 8 * u - midH, midH, buf, tr, tg, tb );
		}
		else
		{
			// chi co dan du tru (luu dan...)
			snprintf( buf, sizeof( buf ), "%d", reserve );
			x = DrawTextShadow( x, y, bigH, buf, r, g, b );
		}

		DrawIcon( ICON_BULLET, x + 4 * u, cy - 34 * u, 28 * u, acc.r, acc.g, acc.b );
	}
}

// ---------------- duoi trai: tien ----------------
void CHudCS2::DrawMoney( float flTime )
{
	const float u = m_flUnit;
	const teamcolor_t acc = TeamAccent( LocalTeam( ));
	const float cy = TrueHeight - 58 * u;
	char buf[24];

	int money = gHUD.m_Money.GetMoney();

	// "+$N" khi tien tang
	if( m_iLastMoney >= 0 && money != m_iLastMoney )
	{
		int delta = money - m_iLastMoney;
		if( delta > 0 )
		{
			m_iMoneyDelta = ( flTime < m_flMoneyDeltaTime ) ? m_iMoneyDelta + delta : delta;
			m_flMoneyDeltaTime = flTime + 2.5f;
		}
	}
	m_iLastMoney = money;

	snprintf( buf, sizeof( buf ), "$%d", money );
	DrawTextShadow( 52 * u, cy - 4 * u - 34 * u, 34 * u, buf, acc.r, acc.g, acc.b );

	if( flTime < m_flMoneyDeltaTime && m_iMoneyDelta > 0 )
	{
		snprintf( buf, sizeof( buf ), "+$%d", m_iMoneyDelta );
		DrawTextShadow( 52 * u, cy - 50 * u - 18 * u, 18 * u, buf, 120, 210, 110 );
	}
}

// ---------------- giua tren: dong ho + diem ----------------
static int CS2_TeamScore( int team )
{
	for( int j = 1; j <= MAX_TEAMS; j++ )
	{
		if( g_TeamInfo[j].teamnumber == team && g_TeamInfo[j].name[0] )
			return g_TeamInfo[j].frags;
	}
	return 0;
}

static int CS2_AliveCount( int team )
{
	int n = 0;
	for( int i = 1; i <= MAX_PLAYERS; i++ )
	{
		if( !g_PlayerInfoList[i].name || !g_PlayerInfoList[i].name[0] )
			continue;
		if( g_PlayerExtraInfo[i].teamnumber == team && !g_PlayerExtraInfo[i].dead )
			n++;
	}
	return n;
}

void CHudCS2::DrawTopBar( void )
{
	const float u = m_flUnit;
	const float cx = TrueWidth * 0.5f;
	const float y = 6 * u;
	const float timerW = 112 * u, timerH = 46 * u;
	const float scoreH = 30 * u;
	char buf[16];

	// dong ho
	FillRect( cx - timerW * 0.5f, y, timerW, timerH, 12, 12, 14, 200 );

	if( gHUD.m_Timer.IsActive( ))
	{
		int left = gHUD.m_Timer.GetSecondsLeft( gHUD.m_flTime );
		bool panic = left <= 10;
		float h = 26 * u;
		snprintf( buf, sizeof( buf ), "%d:%02d", left / 60, left % 60 );
		DrawTextShadow( cx - TextWidth( h, buf ) * 0.5f, y + ( timerH - h ) * 0.5f, h, buf,
			panic ? CS2_RED_R : 245, panic ? CS2_RED_G : 245, panic ? CS2_RED_B : 245 );
	}

	// diem CT (trai) | T (phai) ngay duoi dong ho
	const float sy = y + timerH + 3 * u;
	const float halfW = timerW * 0.5f - 1.5f * u;
	const float numH = 20 * u;

	FillRect( cx - timerW * 0.5f, sy, halfW, scoreH, CS2_CT_BG_R, CS2_CT_BG_G, CS2_CT_BG_B, 230 );
	FillRect( cx + 1.5f * u, sy, halfW, scoreH, CS2_T_BG_R, CS2_T_BG_G, CS2_T_BG_B, 230 );

	snprintf( buf, sizeof( buf ), "%d", CS2_TeamScore( TEAM_CT ));
	DrawTextShadow( cx - timerW * 0.25f - TextWidth( numH, buf ) * 0.5f, sy + ( scoreH - numH ) * 0.5f, numH, buf, 240, 246, 255 );
	snprintf( buf, sizeof( buf ), "%d", CS2_TeamScore( TEAM_TERRORIST ));
	DrawTextShadow( cx + timerW * 0.25f - TextWidth( numH, buf ) * 0.5f, sy + ( scoreH - numH ) * 0.5f, numH, buf, 255, 244, 226 );

	// so nguoi con song: hai ben dong ho
	const float ah = 22 * u, iconS = 22 * u;
	const float ay = y + ( timerH - ah ) * 0.5f;
	teamcolor_t ct = TeamAccent( TEAM_CT ), t = TeamAccent( TEAM_TERRORIST );

	snprintf( buf, sizeof( buf ), "%d", CS2_AliveCount( TEAM_CT ));
	float w = TextWidth( ah, buf );
	float x = cx - timerW * 0.5f - 10 * u - w;
	DrawTextShadow( x, ay, ah, buf, ct.r, ct.g, ct.b );
	DrawIcon( ICON_PERSON, x - iconS - 2 * u, ay, iconS, ct.r, ct.g, ct.b );

	snprintf( buf, sizeof( buf ), "%d", CS2_AliveCount( TEAM_TERRORIST ));
	x = cx + timerW * 0.5f + 10 * u;
	DrawIcon( ICON_PERSON, x, ay, iconS, t.r, t.g, t.b );
	DrawTextShadow( x + iconS + 2 * u, ay, ah, buf, t.r, t.g, t.b );
}

// ---------------- phai: cot vu khi 5 o co dinh ----------------
void CHudCS2::DrawWeaponColumn( void )
{
	const float u = m_flUnit;
	float ws = m_pWpnScale->value;
	if( ws < 0.3f ) ws = 0.3f;
	if( ws > 3.0f ) ws = 3.0f;

	const float s = u * ws;
	const float boxW = 230 * s, boxH = 70 * s, gap = 8 * s;
	const float right = TrueWidth - 16 * s - m_pWpnX->value;
	const float bottom = TrueHeight * 0.80f - m_pWpnY->value;
	const float left = right - boxW;
	const teamcolor_t acc = TeamAccent( LocalTeam( ));
	const WEAPON *active = gHUD.m_Ammo.GetCurrentWeapon();
	char num[4];

	for( int slot = 0; slot < 5; slot++ )
	{
		float top = bottom - ( 5 - slot ) * boxH - ( 4 - slot ) * gap;

		// cac vu khi dang co trong o nay
		WEAPON *list[MAX_WEAPON_POSITIONS + 1];
		int count = 0;
		bool isActive = false;

		for( int pos = 0; pos < MAX_WEAPON_POSITIONS; pos++ )
		{
			WEAPON *p = gWR.GetWeaponSlot( slot, pos );
			if( !p || !( gHUD.m_iWeaponBits & ( 1 << p->iId )))
				continue;
			list[count++] = p;
			if( p == active )
				isActive = true;
		}

		// nen o: luon ve de vi tri co dinh
		if( isActive )
		{
			FillRect( left, top, boxW, boxH, acc.r / 4, acc.g / 4, acc.b / 4, 170 );
			FillRect( left, top, 4 * s, boxH, acc.r, acc.g, acc.b, 255 );
		}
		else
		{
			FillRect( left, top, boxW, boxH, 0, 0, 0, count ? 120 : 55 );
		}
		Outline( left, top, boxW, boxH, 1.5f * s, 255, 255, 255, isActive ? 90 : 35 );

		// so phim
		snprintf( num, sizeof( num ), "%d", slot + 1 );
		DrawTextShadow( right - 10 * s - TextWidth( 16 * s, num ), top + 6 * s, 16 * s, num,
			isActive ? 240 : 170, isActive ? 240 : 170, isActive ? 240 : 170 );

		if( !count )
			continue;

		// icon (luu dan: xep canh nhau)
		float iconH = ( isActive ? 38 : 34 ) * s;
		float maxW = boxW - 46 * s;
		float totalW = 0;

		for( int i = 0; i < count; i++ )
			totalW += DrawSprite( list[i]->hInactive, list[i]->rcInactive, 0, 0, iconH, 0, 0, 0, true ) + ( i ? 6 * s : 0 );

		if( totalW > maxW )
		{
			iconH *= maxW / totalW;
			totalW = maxW;
		}

		float ix = right - 34 * s - totalW;
		float iy = top + ( isActive ? 6 * s : ( boxH - iconH ) * 0.5f );

		for( int i = 0; i < count; i++ )
		{
			bool on = list[i] == active;
			int r = on ? acc.r : 200, g = on ? acc.g : 200, b = on ? acc.b : 200;
			ix += DrawSprite( on ? list[i]->hActive : list[i]->hInactive, on ? list[i]->rcActive : list[i]->rcInactive,
				ix, iy, iconH, r, g, b ) + 6 * s;
		}

		// ten vu khi dang cam
		if( isActive && active )
		{
			const cs2weapon_t *info = CS2_WeaponInfo( active );
			if( info )
			{
				float nh = 14 * s;
				DrawTextShadow( right - 34 * s - TextWidth( nh, info->name ), top + boxH - nh - 7 * s, nh, info->name, 236, 242, 250 );
			}
		}
	}
}
