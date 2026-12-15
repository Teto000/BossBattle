//===================================================
//
// mac用OpenGL描画(段階2: 頂点色とテクスチャのD3D9描画をGL 3.3 coreで再現する)
// Author : Claude Code
//
//===================================================

//----------------------
// インクルード
//----------------------
#include <OpenGL/gl3.h>
#include <cstdio>
#include "renderer.h"

//----------------------
// 内部状態
//----------------------
namespace
{
	GLuint g_program = 0;
	GLuint g_vao = 0, g_vbo = 0, g_ebo = 0;
	GLuint g_whiteTex = 0;	// テクスチャ無しの描画でもサンプラーに有効なテクスチャを持たせる
	GLint g_locWVP = -1, g_locScreen = -1, g_loc2D = -1;
		GLint g_locUseTex = -1, g_locAlphaTest = -1, g_locAlphaRef = -1;
	bool g_bWarnedBaseVertex = false;

	// D3DCOLORはメモリ上BGRAなので、頂点色は.bgraで入れ替える
	// 2D(XYZRHW)は画面ピクセル座標をNDCへ変換し、3D(XYZ)はD3Dの深度0～1をGLの-1～1へ直す
	// uWVPはD3Dの行ベクトル用の行列をそのまま転送するため、GLSL上では転置として読まれる。列ベクトル側に掛ける
	const char* VERTEX_SHADER =
		"#version 330 core\n"
		"layout(location = 0) in vec3 aPos;\n"
		"layout(location = 1) in vec4 aColor;\n"
		"layout(location = 2) in vec2 aTex;\n"
		"uniform mat4 uWVP;\n"
		"uniform vec2 uScreen;\n"
		"uniform int u2D;\n"
		"out vec4 vColor;\n"
		"out vec2 vTex;\n"
		"void main()\n"
		"{\n"
		"	vColor = aColor.bgra;\n"
		"	vTex = aTex;\n"
		"	if (u2D != 0)\n"
		"	{\n"
		"		gl_Position = vec4(aPos.x * 2.0 / uScreen.x - 1.0, 1.0 - aPos.y * 2.0 / uScreen.y, aPos.z * 2.0 - 1.0, 1.0);\n"
		"	}\n"
		"	else\n"
		"	{\n"
		"		vec4 p = uWVP * vec4(aPos, 1.0);\n"
		"		p.z = 2.0 * p.z - p.w;\n"
		"		gl_Position = p;\n"
		"	}\n"
		"}\n";

	const char* FRAGMENT_SHADER =
		"#version 330 core\n"
		"in vec4 vColor;\n"
		"in vec2 vTex;\n"
		"uniform sampler2D uTex;\n"
		"uniform int uUseTex;\n"
		"uniform int uAlphaTest;\n"
		"uniform float uAlphaRef;\n"
		"out vec4 outColor;\n"
		"void main()\n"
		"{\n"
		"	outColor = (uUseTex != 0) ? vColor * texture(uTex, vTex) : vColor;\n"
		"	if (uAlphaTest != 0 && outColor.a <= uAlphaRef)\n"
		"	{\n"
		"		discard;\n"
		"	}\n"
		"}\n";

	GLuint CompileShader(GLenum type, const char* pSource)
	{
		GLuint shader = glCreateShader(type);
		glShaderSource(shader, 1, &pSource, nullptr);
		glCompileShader(shader);

		GLint ok = 0;
		glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
		if (!ok)
		{
			char log[512];
			glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
			std::fprintf(stderr, "shader compile failed: %s\n", log);
		}
		return shader;
	}

	GLenum BlendFactor(DWORD blend)
	{
		switch (blend)
		{
		case D3DBLEND_ZERO:			return GL_ZERO;
		case D3DBLEND_SRCALPHA:		return GL_SRC_ALPHA;
		case D3DBLEND_INVSRCALPHA:	return GL_ONE_MINUS_SRC_ALPHA;
		default:					return GL_ONE;
		}
	}

	GLint FilterMode(DWORD filter)
	{
		return filter == D3DTEXF_LINEAR ? GL_LINEAR : GL_NEAREST;
	}

	GLint AddressMode(DWORD address)
	{
		return address == D3DTADDRESS_CLAMP ? GL_CLAMP_TO_EDGE : GL_REPEAT;
	}

	// 初回使用時にRGBA8をGPUへ転送する(ミップマップなし)
	void UploadTexture(const IDirect3DTexture9& tex)
	{
		GLuint handle = 0;
		glGenTextures(1, &handle);
		glBindTexture(GL_TEXTURE_2D, handle);
		glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, tex.width, tex.height, 0, GL_RGBA, GL_UNSIGNED_BYTE, tex.pixels.data());
		tex.glHandle = handle;
	}
}

//================================
// 初期化(GLコンテキスト作成後に呼ぶ)
//================================
bool PlatformGLInit()
{
	GLuint vs = CompileShader(GL_VERTEX_SHADER, VERTEX_SHADER);
	GLuint fs = CompileShader(GL_FRAGMENT_SHADER, FRAGMENT_SHADER);
	g_program = glCreateProgram();
	glAttachShader(g_program, vs);
	glAttachShader(g_program, fs);
	glLinkProgram(g_program);
	glDeleteShader(vs);
	glDeleteShader(fs);

	GLint ok = 0;
	glGetProgramiv(g_program, GL_LINK_STATUS, &ok);
	if (!ok)
	{
		std::fprintf(stderr, "shader link failed\n");
		return false;
	}

	g_locWVP = glGetUniformLocation(g_program, "uWVP");
	g_locScreen = glGetUniformLocation(g_program, "uScreen");
	g_loc2D = glGetUniformLocation(g_program, "u2D");
	g_locUseTex = glGetUniformLocation(g_program, "uUseTex");
	g_locAlphaTest = glGetUniformLocation(g_program, "uAlphaTest");
	g_locAlphaRef = glGetUniformLocation(g_program, "uAlphaRef");
	glUseProgram(g_program);
	glUniform1i(glGetUniformLocation(g_program, "uTex"), 0);

	const unsigned char white[4] = { 255, 255, 255, 255 };
	glGenTextures(1, &g_whiteTex);
	glBindTexture(GL_TEXTURE_2D, g_whiteTex);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, white);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);

	glGenVertexArrays(1, &g_vao);
	glGenBuffers(1, &g_vbo);
	glGenBuffers(1, &g_ebo);
	glBindVertexArray(g_vao);
	glBindBuffer(GL_ARRAY_BUFFER, g_vbo);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, g_ebo);
	return true;
}

//================================
// GLエラーの確認(非0ならstderrに出す)
//================================
void PlatformGLCheckError(const char* pWhere)
{
	GLenum err = glGetError();
	if (err != GL_NO_ERROR)
	{
		std::fprintf(stderr, "GL error 0x%x (%s)\n", err, pWhere);
	}
}

//================================
// D3D9の描画1回分をGLで描画する
//================================
void PlatformGLDraw(const D3D9DrawCall& call)
{
	GLenum mode;
	UINT count;
	if (call.type == D3DPT_TRIANGLESTRIP)
	{
		mode = GL_TRIANGLE_STRIP;
		count = call.primCount + 2;
	}
	else if (call.type == D3DPT_TRIANGLELIST)
	{
		mode = GL_TRIANGLES;
		count = call.primCount * 3;
	}
	else if (call.type == D3DPT_LINELIST)
	{
		mode = GL_LINES;
		count = call.primCount * 2;
	}
	else
	{
		return;
	}

	if (call.baseVertex != 0)
	{
		if (!g_bWarnedBaseVertex)
		{
			std::fprintf(stderr, "BaseVertexIndex != 0 is not supported; draw skipped\n");
			g_bWarnedBaseVertex = true;
		}
		return;
	}

	// FVFから頂点のオフセットを算出(法線は読み飛ばす)
	const bool b2D = (call.fvf & D3DFVF_XYZRHW) != 0;
	UINT offsetColor = b2D ? 16 : 12;
	if (call.fvf & D3DFVF_NORMAL)
	{
		offsetColor += 12;
	}
	const bool bColor = (call.fvf & D3DFVF_DIFFUSE) != 0;
	const UINT offsetTex = offsetColor + (bColor ? 4 : 0);
	const bool bTex = (call.fvf & D3DFVF_TEX1) != 0 && call.pTexture != nullptr
		&& call.pTexture->pixels.size() == static_cast<size_t>(call.pTexture->width) * call.pTexture->height * 4;

	if (call.stride == 0 || (call.pIndices == nullptr && (call.startVertex + count) * call.stride > call.vertexBytes))
	{
		return;
	}

	glUseProgram(g_program);
	glBindVertexArray(g_vao);

	glBindBuffer(GL_ARRAY_BUFFER, g_vbo);
	glBufferData(GL_ARRAY_BUFFER, call.vertexBytes, call.pVertices, GL_STREAM_DRAW);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, call.stride, nullptr);
	if (bColor)
	{
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, GL_TRUE, call.stride, reinterpret_cast<const void*>(static_cast<uintptr_t>(offsetColor)));
	}
	else
	{
		glDisableVertexAttribArray(1);
		// DIFFUSEが無い法線付き頂点(ライト未実装)はマテリアル色の単色。シェーダーが.bgraで入れ替えるのでbgrの順で渡す
		const D3DMATERIAL9& mat = call.material;
		auto clamp01 = [](float v) { return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v; };
		if (call.fvf & D3DFVF_NORMAL)
		{
			glVertexAttrib4f(1, clamp01(mat.Diffuse.b + mat.Emissive.b), clamp01(mat.Diffuse.g + mat.Emissive.g),
				clamp01(mat.Diffuse.r + mat.Emissive.r), mat.Diffuse.a);
		}
		else
		{
			glVertexAttrib4f(1, 1.0f, 1.0f, 1.0f, 1.0f);	// 法線もDIFFUSEも無ければ白
		}
	}

	if (bTex)
	{
		glEnableVertexAttribArray(2);
		glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, call.stride, reinterpret_cast<const void*>(static_cast<uintptr_t>(offsetTex)));

		glActiveTexture(GL_TEXTURE0);
		if (call.pTexture->glHandle == 0)
		{
			UploadTexture(*call.pTexture);
		}
		glBindTexture(GL_TEXTURE_2D, call.pTexture->glHandle);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, FilterMode(call.minFilter));
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, FilterMode(call.magFilter));
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, AddressMode(call.addressU));
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, AddressMode(call.addressV));
	}
	else
	{
		glDisableVertexAttribArray(2);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, g_whiteTex);
	}
	glUniform1i(g_locUseTex, bTex ? 1 : 0);

	// アルファテストはGREATER固定(他の比較関数は未対応)
	glUniform1i(g_locAlphaTest, (call.alphaTest && call.alphaFunc == D3DCMP_GREATER) ? 1 : 0);
	glUniform1f(g_locAlphaRef, call.alphaRef / 255.0f);

	// 3Dは World*View*Projection をD3DXMatrixMultiplyと同じ順で合成する
	D3DXMATRIX wvp;
	D3DXMatrixMultiply(&wvp, static_cast<const D3DXMATRIX*>(&call.world), static_cast<const D3DXMATRIX*>(&call.view));
	D3DXMatrixMultiply(&wvp, &wvp, static_cast<const D3DXMATRIX*>(&call.proj));
	glUniformMatrix4fv(g_locWVP, 1, GL_FALSE, &wvp.m[0][0]);
	glUniform2f(g_locScreen, static_cast<float>(call.width), static_cast<float>(call.height));
	glUniform1i(g_loc2D, b2D ? 1 : 0);

	// レンダーステート
	if (call.zEnable)
	{
		glEnable(GL_DEPTH_TEST);
		glDepthFunc(GL_LEQUAL);	// D3D9の既定のZFUNC
	}
	else
	{
		glDisable(GL_DEPTH_TEST);
	}

	if (call.cullMode == D3DCULL_NONE)
	{
		glDisable(GL_CULL_FACE);
	}
	else
	{
		glEnable(GL_CULL_FACE);
		glFrontFace(GL_CW);	// D3Dの表面は時計回り。CULL_CCWは反時計回り(裏面)を捨てる
		glCullFace(GL_BACK);
	}

	if (call.alphaBlend)
	{
		glEnable(GL_BLEND);
		glBlendFunc(BlendFactor(call.srcBlend), BlendFactor(call.destBlend));
	}
	else
	{
		glDisable(GL_BLEND);
	}

	if (call.pIndices != nullptr)
	{
		const unsigned short* pIndex = static_cast<const unsigned short*>(call.pIndices) + call.startIndex;
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, g_ebo);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, count * sizeof(unsigned short), pIndex, GL_STREAM_DRAW);
		glDrawElements(mode, count, GL_UNSIGNED_SHORT, nullptr);
	}
	else
	{
		glDrawArrays(mode, call.startVertex, count);
	}
}
