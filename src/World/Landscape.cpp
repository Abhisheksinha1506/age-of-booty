#include "stdafx.h"
#include "Landscape.h"
#include "World.h"

// Singleton!
LandscapeClass Landscape;

//-----------------------------------------------------------------------------

bool USE_UNDERWATER_LANDSCAPE = true;

static MapId g_currentBathymetry = MapId::Invalid;
static int g_numVerts = 0;
static LPDIRECT3DVERTEXBUFFER9 g_pVB        = NULL; // Buffer to hold vertices
static LPDIRECT3DTEXTURE9      g_pTexture   = NULL; // Our texture
static float LANDSCAPE_DEPTH_SCALE = -75.0f;
static IDirect3DPixelShader9* pPixelShader = NULL;
static IDirect3DVertexShader9* pVertexShader = NULL;

//-----------------------------------------------------------------------------

GameEffect m_landEffect; // special effect file for underwater landscape

// Sea Floor
struct LANDSCAPE_VERTEX
{
	Vector3 p; // Vertex position
	Vector3 n; // Vertex normal
	float tu,tv;  // Texture co-ordinate

	static D3DVERTEXELEMENT9* GetElements()
	{
		static D3DVERTEXELEMENT9 decl[] =
		{
			{ 0,  0, D3DDECLTYPE_FLOAT3,   D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
			{ 0, 12, D3DDECLTYPE_FLOAT3,   D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_NORMAL, 0 },
			//{ 0, 24, D3DDECLTYPE_D3DCOLOR, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_COLOR,    0 },
			{ 0, 24, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD,    0 },
			D3DDECL_END()
		};
		return decl;
	}

	static D3DVertexDeclaration* GetVertexDecl(D3DDevice* device)
	{
		static D3DVertexDeclaration* decl = NULL;
		if (decl == NULL)
		{
			D3DVERTEXELEMENT9* elems = GetElements();
			if( FAILED( device->CreateVertexDeclaration( elems, &decl ) ) )
			{
				ASSERT(0);
			}
		}
		return decl;
	}
};

//-----------------------------------------------------------------------------

void LandscapeClass::Render()
{
	D3DDevice *device = Global.GetDevice();
	device->SetSamplerState( 0, D3DSAMP_ADDRESSU, D3DTADDRESS_WRAP );
	device->SetSamplerState( 0, D3DSAMP_ADDRESSV, D3DTADDRESS_WRAP );
	device->SetStreamSource( 0, g_pVB, 0, sizeof(LANDSCAPE_VERTEX) );
	D3DVertexDeclaration* decl = LANDSCAPE_VERTEX::GetVertexDecl(device);
	device->SetVertexDeclaration( decl );
	device->DrawPrimitive( D3DPT_TRIANGLELIST, 0, g_numVerts / 3 );
}

//-----------------------------------------------------------------------------

static void BuildLandscape(Map& map)
{
	TickTimer ticks;
	ticks.Start();

	D3DDevice *device = Global.GetDevice();

	if( g_pVB != NULL )
	{
		g_pVB->Release();
	}
	g_pVB = NULL;


	if( g_pTexture == NULL )
	{
		g_pTexture = Global.GetResources().GetTexture( "Sand" );
	}

	if ( m_landEffect.IsValid() == false )
	{
		if (!m_landEffect.Load("Shaders\\landscape.bin"))
		{
			FATAL("missing landscape effect file!");
		}
	}

	static const int border = 2;		// border wants to be even

	int width = map.GetWidth() + (border * 2);
	int height = map.GetHeight() + (border * 2);

	// Figure out how deep each hex is
	float *grid = new float[ width * height ];
	#define GRID_INDEX(x,y) ((x)*height+(y))
	#define IN_LANDSCAPE_BOUND(__pos) ( unsigned(__pos.X) < (unsigned)width && unsigned(__pos.Y) < (unsigned)height )
	bool done = false;
	float target_depth = 0.0f;
	while( done == false )
	{
		done = true;
		int land = 0;
		for( int y = 0; y < height; y++ )
		{
			for( int x = 0; x < width; x++ )
			{
				int index = GRID_INDEX(x,y);
				if( target_depth == 0 )
				{
					ASSERT(index < width*height);
					Point map_point = Point(x - border, y - border);
					if( (map.InBounds(map_point) == false) || map.IsWater(map_point) )
					{
						done = false;
						grid[index] = -1.0f;
					}
					else
					{
						grid[index] = 0.0f;
						land += 1;
					}
				}
				else
				{
					float current_depth = grid[index];
					if( current_depth == -1.0f )
					{
						done = false;
					}
					else if( current_depth == (target_depth - 1.0f) )
					{
						ForEachHexDirection( dir )
						{
							Point new_pos = Hex::Add( Point(x, y), dir );
							if (IN_LANDSCAPE_BOUND(new_pos))
							{
								index = GRID_INDEX(new_pos.X, new_pos.Y);
								if( (grid[index] == -1.0f) )	// Set depth if adjacent hex is in bounds &&
								{								// still has an unset depth
									grid[index] = target_depth;
								}
							}
						}
					}
				}
			}
		}
		if (land == 0 && target_depth == 0)
		{
			// avoid infinite loop for all water maps
			break;
		}
		target_depth += 1.0f;
	}

	const float u_scale = 0.005f;
	const float v_scale = 0.005f;

	Vector3 offset[6] = 
	{
		Vector3( -Map::TileRadius * 0.5f, 0, Map::TileRadius * Sqrt3 * 0.5f ),
		Vector3( -Map::TileRadius, 0, 0 ),
		Vector3( -Map::TileRadius * 0.5f, 0, -Map::TileRadius * Sqrt3 * 0.5f ),
		Vector3( Map::TileRadius * 0.5f, 0, -Map::TileRadius * Sqrt3 * 0.5f ),
		Vector3( Map::TileRadius, 0, 0 ),
		Vector3( Map::TileRadius * 0.5f, 0, Map::TileRadius * Sqrt3 * 0.5f )
	};

	// Initialize three vertices for rendering a triangle
	g_numVerts = width * height * 3 * 6;
	LANDSCAPE_VERTEX *verts = new LANDSCAPE_VERTEX[ g_numVerts ];
	int vert_index = 0;
	for( int x = 0; x < width; x++ )
	{
		for( int y = 0; y < height; y++ )
		{
			int map_index = GRID_INDEX(x,y);

			ForEachHexDirection( dir )
			{
				float &offset_height = offset[ (int)dir - (int)Hex::DirectionEnum::North ].y;
				Point new_pos = Hex::Add( Point(x, y), dir );
				int index1 = IN_LANDSCAPE_BOUND(new_pos) ? GRID_INDEX(new_pos.X,new_pos.Y) : -1;
				Hex::Direction dir2 = (Hex::Direction)(((((int)dir - (int)Hex::DirectionEnum::North) + 1) % 6) + (int)Hex::DirectionEnum::North);
				new_pos = Hex::Add( Point(x, y), dir2 );
				int index2 = IN_LANDSCAPE_BOUND(new_pos) ? GRID_INDEX(new_pos.X,new_pos.Y) : -1;

				int count = 1;
				float avg = grid[map_index];
				float shallow = grid[map_index];
				if( index1 != -1 ) { avg += grid[index1]; shallow = min(shallow, grid[index1]); count++; }
				if( index2 != -1 ) { avg += grid[index2]; shallow = min(shallow, grid[index2]); count++; }
				avg /= count;
				if( shallow == 0 )
				{
					offset_height = 0.0f;
				}
				else
				{
					offset_height = avg * LANDSCAPE_DEPTH_SCALE;
				}
			}

			for( int i = 0; i < 6; i++ )
			{
				//Vector4 pos_4 = map.WorldPosFromTile( Point( x, y ) );
				//Vector3 pos = Vector3(pos_4.x, pos_4.y, -pos_4.z);
				Vector3 pos;
				pos.x = (x-border) * Map::GetDX();
				pos.y = 0;
				pos.z = -((y-border) * Map::GetDY() + ((x-border) & 1) * (0.5f * Map::GetDY()));

				verts[vert_index].p = pos;
				verts[vert_index].p.y = grid[ map_index ] * LANDSCAPE_DEPTH_SCALE;
				vert_index++;

				verts[vert_index].p = pos + offset[i];
				vert_index++;

				verts[vert_index].p = pos + offset[(i + 1) % 6];
				vert_index++;

				// Calculate normals
				Vector3 v1 = verts[vert_index - 1].p - verts[vert_index - 2].p;
				Vector3 v2 = verts[vert_index - 1].p - verts[vert_index - 3].p;
				Vector4 normal = Vector4::Cross( Vector4(v1,0), Vector4(v2,0) );
				Vector3 n3 = Vector3( normal.x, normal.y, normal.z );
				n3.Normalize();
				verts[vert_index - 1].n = n3;
				verts[vert_index - 2].n = n3;
				verts[vert_index - 3].n = n3;
			}
		}
	}
	delete grid;
	grid = NULL;

	// Smooth normals -------------------->
	// Smoothing the normals consists of two steps, first finding all the
	// coincendent verts, then averaging all of their normals.

	// To find verts in the same spot, we make a hash computed from the (x,y)
	// position of the vert.  Verts in the y-axis are always going to be
	// a multiple of 86.6, so we divide by that value to get an integer.
	// Depending which row you're on, the x values are either n*100+50 as in
	// (50,150,250...) or as n*100 (0,100,200...)  Since we know the y hash
	// will be different in these different columns we divide x by 100 and
	// get a usable hash.  We do tweak this value a bit to make sure rounding
	// errors don't creap into the calculations.
	//
	// The hash is used to index into remap, which is treated like a 2d array.
	// 1st dimension is indexed by the hash value.  2nd dimension is 7 wide.
	// The [0] element is the count of how many of the other 6 elements have
	// values.  We were using a standard vector for this inner array, but this
	// method is quite a bit faster, although a bit more confusing.
	int max_x_hash = (width*2) + (border*4) + 2;
	int max_y_hash = (height*2) + (border*4) + 2;
	int remap_size = max_x_hash * max_y_hash * 7;
	int *remap = new int[remap_size];
	ZeroMemory( remap, sizeof(int) * remap_size );
	const float epsilon = 1.0f;

	// Find out which verts are coincedent...
	for( int i = 0; i < g_numVerts; i++ )
	{
		int hash_x = (int)((border*2) + 1.1f + (verts[i].p.x / 100.0f));
		int hash_y = (int)((border*2) + 1.5f + (verts[i].p.z / -86.6025403f));
		int hash = ((hash_y * max_x_hash) + hash_x) * 7;
		ASSERT( hash_x >= 0 && hash_x < max_x_hash );
		ASSERT( hash_y >= 0 && hash_y < max_y_hash );
		ASSERT( hash >= 0 && hash < remap_size );
		int index = ++remap[hash];
		ASSERT( index >= 1 && index <= 6 );
		remap[hash + index] = i;
	}

	// Average the normals of shared verts...
	for (int remap_index = 0; remap_index < remap_size; remap_index += 7)
	{
		int count = remap[remap_index + 0];
		if (count != 0)
		{
			Vector3 n_avg(Vector3::Zero);
			for (int i = 1; i <= count; i++)
			{
				n_avg += verts[remap[remap_index + i]].n;
			}
			n_avg.Normalize();
			for( int i = 1; i <= count; i++ )
			{
				verts[remap[remap_index + i]].n = n_avg;
			}
		}
	}
	delete remap;
	// <-------------------- end of Smooth normals

	// Set texure coordinates
	for( int i = 0; i < g_numVerts; i++ )
	{
		verts[i].tu = verts[i].p.x * u_scale;
		verts[i].tv = verts[i].p.z * v_scale;
	}

    // Create the vertex buffer.
    if( FAILED( device->CreateVertexBuffer( g_numVerts * sizeof(LANDSCAPE_VERTEX),
											D3DUSAGE_WRITEONLY, 0, D3DPOOL_MANAGED,
											&g_pVB, NULL ) ) )
    {
		delete verts;
        return;
    }

    // Now we fill the vertex buffer. To do this, we need to Lock() the VB to
    // gain access to the vertices. This mechanism is required becuase vertex
    // buffers may be in device memory.
    VOID* pVertices;
    if( FAILED( g_pVB->Lock( 0, g_numVerts * sizeof(LANDSCAPE_VERTEX), (void**)&pVertices, 0 ) ) )
        return ;
    memcpy( pVertices, verts, g_numVerts * sizeof(LANDSCAPE_VERTEX) );
    g_pVB->Unlock();

	g_currentBathymetry = map.GetMapId();
	ticks.Stop("Build underwater landscape");

	delete verts;

    return;
}

//-----------------------------------------------------------------------------

void LandscapeClass::Update(Map& map)
{
	MapId mapId = map.GetMapId();
	if( USE_UNDERWATER_LANDSCAPE && (g_currentBathymetry != mapId) )
	{
		BuildLandscape(map);
	}
}


void LandscapeClass::Draw( const Camera3d &camera )
{
	if( USE_UNDERWATER_LANDSCAPE == false)
	{
		return;
	}

	if( m_landEffect.IsValid() )
	{
		m_landEffect.SetTexture( g_pTexture );
		XMMATRIX world = camera.WorldMatrix();
		XMMATRIX view = camera.ViewMatrix();
		XMMATRIX proj = camera.ProjectionMatrix();
		m_landEffect.SetupView( world, view, proj );
		m_landEffect.SetVectorByName( "EyePosition", camera.GetPosition() );

		m_landEffect.Render( this );
	}
}
