#pragma once

namespace Convert
{
	byte ToByte( const char* str );

	// Converts a string to an integer.
	// "0x" means hex and leading "0" means octal.
	int ToInt( const char* str );

	unsigned ToUnsigned( const char* str );

	// Converts a string to a float.
	float ToFloat( const char* str );

	inline Vector4 ToColor (D3DCOLOR rgb)
	{
		Vector4 color;
		float inv255 = 1.0f/255.0f;
		color.x = D3DCOLOR_GETRED(rgb) * inv255;
		color.y = D3DCOLOR_GETGREEN(rgb) * inv255;
		color.z = D3DCOLOR_GETBLUE(rgb) * inv255;
		color.w = D3DCOLOR_GETALPHA(rgb) * inv255;
		return color;
	}

	// "0" vs. "1"
	// "false" vs. "true" (case insensitive)
	// "off" vs. "on" (case insensitive)
	bool ToBoolean( const char* arg );
};