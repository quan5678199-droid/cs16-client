/*
cs2hud.cpp - HUD kieu CS2 (mod)

Bo cuc theo HUD CS2: mau | huy hieu doi | dan o giua duoi, tien goc duoi trai.
Font: Barlow Semi Condensed (SIL OFL 1.1), atlas tao boi tools/hud/make_font.py.
*/
#include "hud.h"
#include "cl_util.h"
#include "draw_util.h"
#include "triangleapi.h"
#include "cs2hud_font.h"
#include "ammohistory.h"

#define CS2_ICON_TEX_W 512
#define CS2_ICON_TEX_H 64
#define CS2_ICON_CELL  64

// mau chu dao (vang CS2)
#define CS2_GOLD_R 228
#define CS2_GOLD_G 188
#define CS2_GOLD_B 84
#define CS2_RED_R 232
#define CS2_RED_G 72
#define CS2_RED_B 60

int CHudCS2::Init( void )
{
	m_pEnable = CVAR_CREATE( "hud_cs2", "1", FCVAR_ARCHIVE );
	m_pScale = CVAR_CREATE( "hud_cs2_scale", "1", FCVAR_ARCHIVE );
	m_iFontTex = m_iIconTex = 0;
	m_flUnit = 1.0f;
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

bool CHudCS2::Enabled( void ) const
{
	return m_pEnable && m_pEnable->value != 0.0f && m_iFontTex && m_iIconTex;
}

// ---------------------------------------------------------------------------
// tien ich ve
// ---------------------------------------------------------------------------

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

// height = chieu cao cua chu so (px). y = dinh chu so.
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
	float top = y - CS2FONT_DIGIT_TOP * scale; // dinh o glyph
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

// hinh chu nhat ban trong suot (engine tu ve theo toa do HUD -> doi tu pixel that)
void CHudCS2::FillRect( float x, float y, float w, float h, int r, int g, int b, int a )
{
	float s = gHUD.m_flScale > 0 ? gHUD.m_flScale : 1.0f;
	int x1 = (int)( x / s + 0.5f ), y1 = (int)( y / s + 0.5f );
	int x2 = (int)( ( x + w ) / s + 0.5f ), y2 = (int)( ( y + h ) / s + 0.5f );

	if( x2 <= x1 ) x2 = x1 + 1;
	if( y2 <= y1 ) y2 = y1 + 1;

	FillRGBABlend( x1, y1, x2 - x1, y2 - y1, r, g, b, a );
}

// nen mo dan sang phai (nhu dai nen goc HUD CS2)
void CHudCS2::FillFadeRight( float x, float y, float w, float h, int r, int g, int b, int a )
{
	const int steps = 48;
	float sw = w / steps;

	for( int i = 0; i < steps; i++ )
	{
		float k = 1.0f - (float)i / steps;
		FillRect( x + i * sw, y, sw + 1, h, r, g, b, (int)( a * k * k ));
	}
}

// ---------------------------------------------------------------------------
// ve
// ---------------------------------------------------------------------------

int CHudCS2::Draw( float flTime )
{
	if( !Enabled( ))
		return 1;

	float scale = m_pScale->value;
	if( scale < 0.5f ) scale = 0.5f;
	if( scale > 2.0f ) scale = 2.0f;
	m_flUnit = TrueHeight / 1080.0f * scale;

	if( !( gHUD.m_iWeaponBits & ( 1 << WEAPON_SUIT )) || gEngfuncs.IsSpectateOnly() || g_iUser1 )
		return 1;

	if( gHUD.m_iHideHUDDisplay & HIDEHUD_ALL )
		return 1;

	DrawBottomCenter();

	if( !( gHUD.m_iHideHUDDisplay & HIDEHUD_MONEY ))
		DrawMoney();

	if( !( gHUD.m_iHideHUDDisplay & HIDEHUD_TIMER ))
		DrawTopBar();

	return 1;
}

// chu co bong mo phia duoi-phai cho de doc tren nen sang
float CHudCS2::DrawTextShadow( float x, float y, float height, const char *str, int r, int g, int b )
{
	float o = height * 0.06f;
	if( o < 1.0f ) o = 1.0f;
	DrawText( x + o, y + o, height, str, 16, 14, 10 );
	return DrawText( x, y, height, str, r, g, b );
}

// duong ke mo dan ve mot phia (fadeLeft = mo dan sang trai)
void CHudCS2::FillLineFade( float xCenter, float y, float halfW, float h, int r, int g, int b, int a, bool fadeLeft )
{
	const int steps = 32;
	float sw = halfW / steps;

	for( int i = 0; i < steps; i++ )
	{
		float k = 1.0f - (float)i / steps; // 1 o sat huy hieu -> 0 o dau mut
		float x = fadeLeft ? xCenter - ( i + 1 ) * sw : xCenter + i * sw;
		FillRect( x, y, sw + 0.5f, h, r, g, b, (int)( a * k ));
	}
}

void CHudCS2::DrawBottomCenter( void )
{
	const float u = m_flUnit;
	const float W = TrueWidth, H = TrueHeight;
	const float cx = W * 0.5f;
	const float cy = H - 52 * u;           // tam huy hieu
	const float emblem = 58 * u;
	const float bigH = 34 * u;             // chieu cao so lon (mau, dan trong bang)
	const float smallH = 20 * u;           // so nho (dan du tru, giap)
	char buf[16];

	// --- huy hieu doi + duong ke ---
	int team = 0;
	int me = gHUD.m_Scoreboard.m_iPlayerNum;
	if( me >= 1 && me <= MAX_PLAYERS )
		team = g_PlayerExtraInfo[me].teamnumber;

	FillLineFade( cx - emblem * 0.62f, cy - 1 * u, 240 * u, 2 * u, CS2_GOLD_R, CS2_GOLD_G, CS2_GOLD_B, 150, true );
	FillLineFade( cx + emblem * 0.62f, cy - 1 * u, 240 * u, 2 * u, CS2_GOLD_R, CS2_GOLD_G, CS2_GOLD_B, 150, false );

	FillRect( cx - emblem * 0.5f + 4 * u, cy - emblem * 0.5f + 4 * u, emblem - 8 * u, emblem - 8 * u, 0, 0, 0, 90 );
	DrawIcon( team == TEAM_TERRORIST ? ICON_EMBLEM_T : ICON_EMBLEM_CT, cx - emblem * 0.5f, cy - emblem * 0.5f, emblem, 210, 200, 170 );

	// --- mau (ben trai huy hieu, can phai) ---
	if( !( gHUD.m_iHideHUDDisplay & HIDEHUD_HEALTH ))
	{
		int health = gHUD.m_Health.m_iHealth;
		if( health < 0 ) health = 0;

		bool low = health <= 20;
		int r = low ? CS2_RED_R : CS2_GOLD_R, g = low ? CS2_RED_G : CS2_GOLD_G, b = low ? CS2_RED_B : CS2_GOLD_B;

		snprintf( buf, sizeof( buf ), "%d", health );
		float w = TextWidth( bigH, buf );
		float right = cx - 210 * u;
		float x = right - w;
		float y = cy - bigH * 0.5f - 3 * u;

		DrawTextShadow( x, y, bigH, buf, r, g, b );

		// gach chan = thanh mau
		float frac = health > 100 ? 1.0f : health / 100.0f;
		float lineY = y + bigH + 5 * u;
		FillRect( x, lineY, w, 3 * u, r, g, b, 60 );
		FillRect( x, lineY, w * frac, 3 * u, r, g, b, 235 );

		// giap: icon + so nho ben trai mau, chi hien khi co giap
		int armor = gHUD.m_Battery.GetArmor();
		if( armor > 0 )
		{
			snprintf( buf, sizeof( buf ), "%d", armor );
			float aw = TextWidth( smallH, buf );
			float iconS = 26 * u;
			float ax = x - 22 * u - aw;
			float ay = cy - smallH * 0.5f - 2 * u;

			DrawTextShadow( ax, ay, smallH, buf, CS2_GOLD_R, CS2_GOLD_G, CS2_GOLD_B );
			DrawIcon( gHUD.m_Battery.HasHelmet() ? ICON_ARMOR_HELMET : ICON_ARMOR,
				ax - iconS - 6 * u, cy - iconS * 0.5f - 2 * u, iconS, CS2_GOLD_R, CS2_GOLD_G, CS2_GOLD_B );
		}
	}

	// --- dan (ben phai huy hieu) ---
	WEAPON *pw = gHUD.m_Ammo.GetCurrentWeapon();
	if( pw && pw->iAmmoType > 0 && !( gHUD.m_iHideHUDDisplay & HIDEHUD_WEAPONS ))
	{
		int reserve = gWR.CountAmmo( pw->iAmmoType );
		float x = cx + 210 * u;
		float y = cy - bigH * 0.5f - 3 * u;

		int r = CS2_GOLD_R, g = CS2_GOLD_G, b = CS2_GOLD_B;

		if( pw->iClip >= 0 )
		{
			// het dan trong bang -> do
			if( pw->iClip == 0 )
				r = CS2_RED_R, g = CS2_RED_G, b = CS2_RED_B;

			snprintf( buf, sizeof( buf ), "%d", pw->iClip );
			x = DrawTextShadow( x, y, bigH, buf, r, g, b );

			// vach ngan
			x += 10 * u;
			FillRect( x, cy - 14 * u, 2 * u, 26 * u, 220, 210, 190, 170 );
			x += 9 * u;

			snprintf( buf, sizeof( buf ), "%d", reserve );
			x = DrawTextShadow( x, cy - smallH * 0.5f - 1 * u, smallH, buf, 230, 225, 210 );
		}
		else
		{
			// vu khi chi co dan du tru (luu dan...)
			snprintf( buf, sizeof( buf ), "%d", reserve );
			x = DrawTextShadow( x, y, bigH, buf, r, g, b );
		}

		DrawIcon( ICON_BULLET, x + 4 * u, cy - 16 * u, 28 * u, CS2_GOLD_R, CS2_GOLD_G, CS2_GOLD_B );
	}
}

void CHudCS2::DrawMoney( void )
{
	const float u = m_flUnit;
	char buf[24];

	snprintf( buf, sizeof( buf ), "$%d", gHUD.m_Money.GetMoney() );
	DrawTextShadow( 56 * u, TrueHeight - 52 * u - 17 * u, 34 * u, buf, CS2_GOLD_R, CS2_GOLD_G, CS2_GOLD_B );
}

// --- giua tren: diem CT | dong ho | diem T, so nguoi con song ben duoi ---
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
	const float y = 8 * u, h = 44 * u;
	const float timerW = 96 * u, scoreW = 64 * u, gap = 4 * u;
	const float numH = 24 * u;
	char buf[16];

	// dong ho
	FillRect( cx - timerW * 0.5f, y, timerW, h, 12, 12, 12, 175 );

	if( gHUD.m_Timer.IsActive( ))
	{
		int left = gHUD.m_Timer.GetSecondsLeft( gHUD.m_flTime );
		snprintf( buf, sizeof( buf ), "%d:%02d", left / 60, left % 60 );
		bool panic = left <= 10;
		DrawTextShadow( cx - TextWidth( numH, buf ) * 0.5f, y + ( h - numH ) * 0.5f, numH, buf,
			panic ? CS2_RED_R : 240, panic ? CS2_RED_G : 240, panic ? CS2_RED_B : 235 );
	}

	// diem CT (trai) va T (phai)
	const float ctX = cx - timerW * 0.5f - gap - scoreW;
	const float tX = cx + timerW * 0.5f + gap;

	FillRect( ctX, y, scoreW, h, 40, 75, 120, 190 );
	FillRect( tX, y, scoreW, h, 130, 95, 30, 190 );

	snprintf( buf, sizeof( buf ), "%d", CS2_TeamScore( TEAM_CT ));
	DrawTextShadow( ctX + ( scoreW - TextWidth( numH, buf )) * 0.5f, y + ( h - numH ) * 0.5f, numH, buf, 235, 240, 250 );
	snprintf( buf, sizeof( buf ), "%d", CS2_TeamScore( TEAM_TERRORIST ));
	DrawTextShadow( tX + ( scoreW - TextWidth( numH, buf )) * 0.5f, y + ( h - numH ) * 0.5f, numH, buf, 250, 240, 225 );

	// so nguoi con song
	const float aliveH = 14 * u, ay = y + h + 6 * u;
	snprintf( buf, sizeof( buf ), "%d", CS2_AliveCount( TEAM_CT ));
	DrawTextShadow( ctX + ( scoreW - TextWidth( aliveH, buf )) * 0.5f, ay, aliveH, buf, 170, 195, 230 );
	snprintf( buf, sizeof( buf ), "%d", CS2_AliveCount( TEAM_TERRORIST ));
	DrawTextShadow( tX + ( scoreW - TextWidth( aliveH, buf )) * 0.5f, ay, aliveH, buf, 235, 205, 150 );
}
