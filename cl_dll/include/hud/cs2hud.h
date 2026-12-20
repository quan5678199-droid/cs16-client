/*
cs2hud.h - HUD kieu CS2 (mod)
Bat/tat bang cvar hud_cs2 (1 = bat). Co chu chinh bang hud_cs2_scale.
*/
#pragma once
#ifndef CS2HUD_H
#define CS2HUD_H

class CHudCS2 : public CHudBase
{
public:
	int Init( void );
	int VidInit( void );
	int Draw( float flTime );

	bool Enabled( void ) const;

	enum
	{
		ICON_HEALTH = 0,
		ICON_ARMOR,
		ICON_ARMOR_HELMET,
		ICON_BULLET,
		ICON_EMBLEM_CT,
		ICON_EMBLEM_T,
		ICON_COUNT
	};

	// tien ich ve - toa do tinh bang pixel that cua man hinh
	float Unit( void ) const { return m_flUnit; }
	float TextWidth( float height, const char *str ) const;
	float DrawText( float x, float y, float height, const char *str, int r, int g, int b );
	void DrawIcon( int icon, float x, float y, float size, int r, int g, int b );
	void FillRect( float x, float y, float w, float h, int r, int g, int b, int a );
	void FillFadeRight( float x, float y, float w, float h, int r, int g, int b, int a );

private:
	void DrawBottomCenter( void );
	void DrawMoney( void );
	void DrawTopBar( void );
	float DrawTextShadow( float x, float y, float height, const char *str, int r, int g, int b );
	void FillLineFade( float xCenter, float y, float halfW, float h, int r, int g, int b, int a, bool fadeLeft );
	void BeginTextured( int texture );

	cvar_t *m_pEnable;
	cvar_t *m_pScale;
	int m_iFontTex;
	int m_iIconTex;
	float m_flUnit; // 1 don vi thiet ke (man 1080p) tinh ra pixel that
};

#endif // CS2HUD_H
