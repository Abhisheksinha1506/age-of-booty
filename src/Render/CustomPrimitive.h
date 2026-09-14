#pragma once

struct CustomPrimitiveVertex;

//Simple class to create primitives
//  NOT INTENDED FOR PER FRAME CREATION!  Create once and reuse.
class CustomPrimitive : public IRenderable
{
public:
	CustomPrimitive(GameEffect *effect, D3DPRIMITIVETYPE primType, int estimatedNumPoints);

	~CustomPrimitive();

	void BeginBuild();

	void EndBuild();

	void AddPoint( Vector3 pos );

	void AddNormal( Vector3 normal );

	void AddUV( Vector2 uv );

	void Draw( const Camera3d &camera, const Matrix *world );

	GameEffect * GetEffect();

	void SetTexture(const char * textureName, const char * effectTextureName);

	//IRenderable
	virtual void Render();

private:
	IDirect3DVertexBuffer9 * mVertexBuffer;
	GameEffect * mEffect;
	D3DPRIMITIVETYPE mPrimType;

	std::list<IDirect3DTexture9*> mTextureList;

	int mNumPoints;

	int mEstimatedNumPoints;
	int mAllocatedNumPoints;
	CustomPrimitiveVertex * mBuildList;
};