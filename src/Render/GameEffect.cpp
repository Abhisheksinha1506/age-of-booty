#include "stdafx.h"
#include "GameEffect.h"

//std::list<GameEffect *> AllGameEffects;

#if 0 // XXX
HRESULT SaveUPDBFile(LPD3DXSHADER_COMPILE_PARAMETERSA pParameters)
{
    HANDLE hFile = INVALID_HANDLE_VALUE;
	HRESULT hr = E_FAIL;

	// Chack arg.
    if(pParameters == NULL) {
        goto Exit;
    }

    // Check to see if UPDB data was generated.
    LPD3DXBUFFER pUPDBBuffer = pParameters->pUPDBBuffer;
    
  
    if(pUPDBBuffer == NULL)
    {
		OutputDebugStringA("ERROR: No UPDB data was generated. UPDB file not saved.\n");
        goto Exit;
    }

    if(pUPDBBuffer->GetBufferSize() == 0) {
        OutputDebugStringA("ERROR: UPDB data was 0 bytes. UPDB file not saved.\n");
        goto Exit;
    }

	// Create the UPDB file.
    hFile = CreateFile(pParameters->UPDBPath, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
            FILE_ATTRIBUTE_NORMAL, NULL);


    if(INVALID_HANDLE_VALUE == hFile)
    {
        OutputDebugStringA("ERROR: Couldn't create UPDB file.\n");
        goto Exit;
    }
  

    DWORD bytesWritten = 0;
    DWORD bytesToWrite = pUPDBBuffer->GetBufferSize();

    if(!WriteFile(hFile, pUPDBBuffer->GetBufferPointer(), bytesToWrite,
            &bytesWritten, NULL) || bytesWritten != bytesToWrite)
    {
         OutputDebugStringA("ERROR: Couldn't write UPDB file.\n");
        goto Exit;
    }

	// If we made it this far, we need to return S_OK.
	hr = S_OK;

Exit:
    if(hFile != INVALID_HANDLE_VALUE)
    {
        CloseHandle(hFile);
    }

    if(pUPDBBuffer != NULL)
    {
        pUPDBBuffer->Release();
        pParameters->pUPDBBuffer = NULL;
    }

    return hr;
}
#endif //XXX
//-----------------------------------------------------------------------------

GameEffect::~GameEffect( void )
{
	if ( m_effect )
	{
		m_effect->Release();
		m_effect = NULL;
	}

	Global.AllGameEffects.remove( this );
}

bool GameEffect::Load (const char* fname)
{
/*
	VOID* pCode;
	DWORD dwSize;

	if( FAILED( ATG::LoadFile( fname, &pCode, &dwSize ) ) )
		return false;
*/
	// Compile an effect
	LPD3DXBUFFER pEffectData;
	LPD3DXBUFFER pErrorList;

//XXX	DWORD CompileFlags = D3DXSHADER_FXLPARAMETERS_AS_VARIABLE_NAMES;
	DWORD CompileFlags = 0;

	D3DXMACRO defs[2];
	defs[0].Name = NULL;
	defs[0].Definition = NULL;
/*
	defs[0].Name = "XBOX";		// allow distinction between PC & XBOX
	defs[0].Definition = "1";
	defs[1].Name = NULL;		// terminate list
	defs[1].Definition = NULL;
*/
	HRESULT hr = D3DXCreateEffectFromFile( ATG::g_pd3dDevice, fname, defs, NULL, CompileFlags, NULL, &m_effect, &pErrorList );
	if ( FAILED(hr) )
	{
		const char *str = (const char*)pErrorList->GetBufferPointer();
		ATG::FatalError( "Couldn't compile effect\n%s\n", str );
		pErrorList->Release();
		return false;
	}
#if 0 //XXX

#if 1 // debug shader

	D3DXSHADER_COMPILE_PARAMETERS  compileParams;
	ZeroMemory( &compileParams, sizeof(compileParams) );
	compileParams.Flags = D3DXSHADEREX_GENERATE_UPDB;
	char buffer[256];
	strcpy(buffer,fname);
	strcpy(buffer+6,fname+14);
	*strstr(buffer,".fx") = 0;
	strcat(buffer,".updb");
	compileParams.UPDBPath = buffer; //"game:\\mygame.updb"; //"xe:\\DebugShaders\\myGame.updb";


	if( FAILED( FXLCompileEffectEx( (CHAR*)pCode, dwSize,
								  defs, NULL,
								  CompileFlags,
								  &pEffectData, &pErrorList, &compileParams ) ) )
#else // normal compile
	if( FAILED( FXLCompileEffect( (CHAR*)pCode, dwSize,
								  defs, NULL,
								  CompileFlags,
								  &pEffectData, &pErrorList ) ) )
#endif

	{
		const char *str = (const char*)pErrorList->GetBufferPointer();
		ATG::FatalError( "Couldn't compile effect\n%s\n", str );
		pErrorList->Release();
	}

SaveUPDBFile(&compileParams);

	// Create effect
	if( FAILED( FXLCreateEffect( ATG::g_pd3dDevice, pEffectData->GetBufferPointer(),
								 NULL, &m_effect ) ) )
		ATG::FatalError( "Couldn't compile effect\n" );
	ATG::UnloadFile( pCode );
	pEffectData->Release();
#endif // XXX

//	Enumerate();

	Global.AllGameEffects.push_back( this );

	return true;
}

//-----------------------------------------------------------------------------

void GameEffect::SetupView(XMMATRIX world, XMMATRIX view, XMMATRIX proj)
{
	if (m_effect != NULL)
	{
		// PCI - adjust model vertices for Right-Handed coordinate system
		XMMATRIX bone = XMMatrixIdentity();
		bone.SetRow(0, XMVectorSet(1,0,0,0) );
		bone.SetRow(1, XMVectorSet(0,1,0,0) );
		bone.SetRow(2, XMVectorSet(0,0,-1,0) );
		bone.SetRow(3, XMVectorSet(0,0,0,1) );
		XMMATRIX xform = XMMatrixMultiply(bone,world);

		SetMatrixByName("World", &xform);
		SetMatrixByName("View", &view);
		SetMatrixByName("Projection", &proj);
	}
}

//-----------------------------------------------------------------------------

void GameEffect::Enumerate()
{
#ifdef _DEBUG
	FXLEFFECT_DESC desc;
	m_effect->GetDesc(&desc);

	float f;
	Vector4 v;
	Matrix m;

	for (unsigned i=0; i<desc.Parameters; i++)
	{
		FXLHANDLE p = m_effect->GetParameter(NULL, i);
		FXLPARAMETER_DESC desc;
		m_effect->GetParameterDesc(p,&desc);

		switch (desc.Class)
		{
		case D3DXPC_SCALAR:
			m_effect->GetFloat( p, &f );
			break;
		case D3DXPC_VECTOR:
			m_effect->GetVector( p, &v );
			break;
		case D3DXPC_MATRIX_ROWS:
		case D3DXPC_MATRIX_COLUMNS:
			m_effect->GetMatrix( p, &m );
			break;
		case D3DXPC_OBJECT:
		case D3DXPC_STRUCT:
			break;
		}

		OutputDebugString(desc.Name);
		OutputDebugString("\n");
	}
#endif
}

//-----------------------------------------------------------------------------

void GameEffect::Render (IRenderable* draw, int flags)
{
	if (draw != NULL)
	{
		if (m_effect != NULL)
		{
			//Enumerate();

			D3DXHANDLE hTechnique = m_effect->GetTechnique( 0 );
			m_effect->SetTechnique( hTechnique );

			UINT nPasses;

			m_effect->Begin( &nPasses, flags );
			//m_effect->BeginTechniqueFromIndex(0,flags);
			//FXLTECHNIQUE_DESC desc;
			//FXLHANDLE tech = m_effect->GetActiveTechnique();
			for (unsigned i=0; i<nPasses; i++)
			{
				//m_effect->BeginPassFromIndex(i);
				m_effect->BeginPass( i );
				m_effect->CommitChanges();

				draw->Render();

				m_effect->EndPass();
			}
			//m_effect->EndTechnique();
			m_effect->End();
		}
	}
}

void GameEffect::Render (IRenderable* draw, FXLHANDLE tech, int flags)
{
	if (draw != NULL)
	{
		if (m_effect != NULL)
		{
			//m_effect->BeginTechnique(tech,flags);
			UINT  nPasses;
			m_effect->Begin( &nPasses, flags );
			FXLTECHNIQUE_DESC desc;
			m_effect->GetTechniqueDesc(tech, &desc);
			for (unsigned i=0; i<desc.Passes; i++)
			{
				//m_effect->BeginPassFromIndex(i);
				m_effect->BeginPass( i );
				m_effect->CommitChanges();

				draw->Render();

				m_effect->EndPass();
			}
			//m_effect->EndTechnique();
			m_effect->End();
		}
	}
}
