/*
cs2hud.cpp - HUD kieu CS2 (mod)

Buoc 1: cum mau + giap goc duoi trai.
Font: Barlow Semi Condensed (SIL OFL 1.1), atlas tao boi tools/hud/make_font.py.
*/
#include "hud.h"
#include "cl_util.h"
#include "draw_util.h"
#include "triangleapi.h"
#include "cs2hud_font.h"

#define CS2_ICON_TEX_W 256
#define CS2_ICON_TEX_H 64
#define CS2_ICON_CELL  64

// mau chu dao
#define CS2_WHITE_R 235
#define CS2_WHITE_G 235
#define CS2_WHITE_B 235
#define CS2_RED_R 235
#define CS2_RED_G 70
#define CS2_RED_B 70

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

	if( !( gHUD.m_iHideHUDDisplay & HIDEHUD_HEALTH ) && !gEngfuncs.IsSpectateOnly()
		&& ( gHUD.m_iWeaponBits & ( 1 << WEAPON_SUIT )))
	{
		DrawHealthArmor();
	}

	return 1;
}

void CHudCS2::DrawHealthArmor( void )
{
	const float u = m_flUnit;
	const float H = TrueHeight;

	int health = gHUD.m_Health.m_iHealth;
	int armor = gHUD.m_Battery.GetArmor();
	bool helmet = gHUD.m_Battery.HasHelmet();

	if( health < 0 ) health = 0;
	if( armor < 0 ) armor = 0;

	const float panelH = 70 * u;
	const float panelY = H - 16 * u - panelH;
	const float numH = 40 * u;                  // chieu cao chu so
	const float numY = panelY + ( panelH - numH ) * 0.5f;
	const float iconS = 34 * u;
	const float iconY = panelY + ( panelH - iconS ) * 0.5f;
	const float barW = 84 * u, barH = 6 * u;
	const float barY = numY + numH - barH;      // thanh nam ngang day chu so

	// nen mo
	FillFadeRight( 0, panelY, 620 * u, panelH, 0, 0, 0, 150 );

	char buf[16];

	// --- mau ---
	bool low = health <= 20;
	int r = low ? CS2_RED_R : CS2_WHITE_R, g = low ? CS2_RED_G : CS2_WHITE_G, b = low ? CS2_RED_B : CS2_WHITE_B;

	float x = 26 * u;
	DrawIcon( ICON_HEALTH, x, iconY, iconS, r, g, b );
	x += iconS + 12 * u;

	// thanh mau dat o vi tri co dinh (sau cho rong cua "100") de khong nhay theo so
	const float numW = TextWidth( numH, "100" );

	snprintf( buf, sizeof( buf ), "%d", health );
	DrawText( x, numY, numH, buf, r, g, b );
	x += numW + 12 * u;

	float frac = health > 100 ? 1.0f : health / 100.0f;
	FillRect( x, barY, barW, barH, 255, 255, 255, 45 );
	FillRect( x, barY, barW * frac, barH, r, g, b, 230 );

	// --- giap ---
	x = 300 * u;
	int ar = CS2_WHITE_R, ag = CS2_WHITE_G, ab = CS2_WHITE_B;

	DrawIcon( helmet ? ICON_ARMOR_HELMET : ICON_ARMOR, x, iconY, iconS, ar, ag, ab );
	x += iconS + 12 * u;

	snprintf( buf, sizeof( buf ), "%d", armor );
	DrawText( x, numY, numH, buf, ar, ag, ab );
	x += numW + 12 * u;

	frac = armor > 100 ? 1.0f : armor / 100.0f;
	FillRect( x, barY, barW, barH, 255, 255, 255, 45 );
	FillRect( x, barY, barW * frac, barH, ar, ag, ab, 230 );
}
