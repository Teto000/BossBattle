//===================================================
//
// DirectX9互換ヘッダー(ASCII形式のXファイルの読込。GL非依存)
// Author : Claude Code
//
//===================================================
#ifndef _DX9_COMPAT_XFILE_H_
#define _DX9_COMPAT_XFILE_H_

#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <utility>
#include <vector>

//=======================================
// 読込結果の材質(Diffuse・Specular・Emissive・光沢)
//=======================================
struct XFileMaterial
{
	float diffuse[4];
	float power;
	float specular[3];
	float emissive[3];
};

//=======================================
// 読込結果のメッシュ(頂点は位置+法線の24バイト。インデックスは材質順に並べた三角形リスト)
//=======================================
struct XFileMesh
{
	std::vector<float> vertices;			// 1頂点あたりx,y,z,nx,ny,nz
	std::vector<unsigned short> indices;
	std::vector<XFileMaterial> materials;
	std::vector<unsigned> subsetStart;		// 材質ごとの開始インデックス
	std::vector<unsigned> subsetTriangles;	// 材質ごとの三角形数
};

//=======================================
// Xファイル(ASCII)のパーサー
// 対応: Mesh / MeshMaterialList / Material / MeshNormals。ほかのブロック(template含む)は{}の対応で読み飛ばす
// 区切り(; ,)は空白と同じに扱い、数値だけを順に読む
//=======================================
class XFileParser
{
public:
	static const unsigned MAX_MATERIALS = 32;	// ゲーム側のD3DXCOLOR配列の上限

	// 読込に成功したらtrue。失敗時はoutの中身は不定
	static bool Load(const char* pPath, XFileMesh& out)
	{
		FILE* pFile = std::fopen(pPath, "rb");
		if (pFile == nullptr) return false;

		XFileParser parser;
		char buf[4096];
		size_t n;
		while ((n = std::fread(buf, 1, sizeof(buf), pFile)) > 0) parser.m_src.append(buf, n);
		std::fclose(pFile);

		return parser.ParseFile(out);
	}

private:
	std::string m_src;
	size_t m_pos = 0;

	// 次のトークン(単語・数値・{・})を返す。終端はfalse
	bool Next(std::string& tok)
	{
		while (m_pos < m_src.size() && IsSeparator(m_src[m_pos])) m_pos++;
		if (m_pos >= m_src.size()) return false;

		const size_t begin = m_pos;
		if (m_src[m_pos] == '{' || m_src[m_pos] == '}') m_pos++;
		else while (m_pos < m_src.size() && !IsSeparator(m_src[m_pos]) && m_src[m_pos] != '{' && m_src[m_pos] != '}') m_pos++;
		tok.assign(m_src, begin, m_pos - begin);
		return true;
	}

	static bool IsSeparator(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == ';' || c == ','; }

	bool ReadFloat(float& v)
	{
		std::string t;
		if (!Next(t) || t == "{" || t == "}") return false;
		char* pEnd = nullptr;
		v = std::strtof(t.c_str(), &pEnd);
		return *pEnd == '\0';
	}

	bool ReadUInt(unsigned& v)
	{
		std::string t;
		if (!Next(t) || t == "{" || t == "}") return false;
		char* pEnd = nullptr;
		unsigned long l = std::strtoul(t.c_str(), &pEnd, 10);
		v = static_cast<unsigned>(l);
		return *pEnd == '\0' && t[0] != '-';
	}

	// 開き括弧の直後から、対応する閉じ括弧の次までを読み飛ばす
	bool SkipBlock()
	{
		std::string t;
		for (int depth = 1; depth > 0;)
		{
			if (!Next(t)) return false;
			if (t == "{") depth++;
			else if (t == "}") depth--;
		}
		return true;
	}

	// ブロックの先頭(型名 [名前] {)を読む。閉じ括弧ならbEndをtrueにして返す。{だけの参照ブロックはtypeを"{"にして返す
	bool ReadBlockHead(std::string& type, bool& bEnd)
	{
		bEnd = false;
		std::string t;
		if (!Next(type)) return false;
		if (type == "}") { bEnd = true; return true; }
		if (type == "{") return true;
		if (!Next(t)) return false;
		if (t != "{")
		{
			if (!Next(t) || t != "{") return false;	// t = 名前
		}
		return true;
	}

	bool ParseFile(XFileMesh& out)
	{
		// 1行目は "xof 0302txt 0064"
		const size_t eol = m_src.find('\n');
		if (m_src.size() < 16 || m_src.compare(0, 4, "xof ") != 0 || m_src.compare(8, 4, "txt ") != 0 || eol == std::string::npos) return false;
		m_pos = eol;

		// 最初のMeshだけを読む
		std::string type;
		bool bEnd = false;
		while (ReadBlockHead(type, bEnd) && !bEnd)
		{
			if (type == "Mesh") return ParseMesh(out);
			if (!SkipBlock()) return false;
		}
		return false;
	}

	bool ParseMesh(XFileMesh& out)
	{
		unsigned nVertices = 0, nFaces = 0;
		if (!ReadUInt(nVertices) || nVertices > 65535) return false;
		std::vector<float> pos(nVertices * 3);
		for (size_t i = 0; i < pos.size(); i++) if (!ReadFloat(pos[i])) return false;

		if (!ReadUInt(nFaces)) return false;
		std::vector<std::vector<unsigned> > faces(nFaces);
		for (unsigned f = 0; f < nFaces; f++)
		{
			unsigned cnt = 0;
			if (!ReadUInt(cnt) || cnt < 3) return false;
			faces[f].resize(cnt);
			for (unsigned k = 0; k < cnt; k++) if (!ReadUInt(faces[f][k]) || faces[f][k] >= nVertices) return false;
		}

		std::vector<unsigned> faceMaterial(nFaces, 0);
		std::vector<float> normals;
		std::vector<std::vector<unsigned> > normalFaces;
		std::vector<XFileMaterial> materials;

		std::string type;
		bool bEnd = false;
		while (ReadBlockHead(type, bEnd) && !bEnd)
		{
			bool ok = true;
			if (type == "MeshMaterialList") ok = ParseMaterialList(nFaces, faceMaterial, materials);
			else if (type == "MeshNormals") ok = ParseNormals(nFaces, normals, normalFaces);
			else ok = SkipBlock();
			if (!ok) return false;
		}
		if (!bEnd) return false;
		for (size_t f = 0; f < normalFaces.size(); f++) if (normalFaces[f].size() != faces[f].size()) return false;

		if (materials.empty())
		{
			XFileMaterial def = { { 1.0f, 1.0f, 1.0f, 1.0f }, 0.0f, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } };
			materials.push_back(def);
		}
		if (materials.size() > MAX_MATERIALS) return false;
		for (unsigned f = 0; f < nFaces; f++) if (faceMaterial[f] >= materials.size()) return false;

		// (頂点添字, 法線添字)の組ごとに頂点を作り、四角形以上は(0,k,k+1)の扇に分ける
		std::map<std::pair<unsigned, unsigned>, unsigned short> remap;
		std::vector<std::vector<unsigned short> > perMaterial(materials.size());
		for (unsigned f = 0; f < nFaces; f++)
		{
			std::vector<unsigned short> idx;
			for (unsigned k = 0; k < faces[f].size(); k++)
			{
				const unsigned vi = faces[f][k];
				const unsigned ni = (f < normalFaces.size()) ? normalFaces[f][k] : 0xffffffffu;
				const std::pair<unsigned, unsigned> key(vi, ni);
				std::map<std::pair<unsigned, unsigned>, unsigned short>::iterator it = remap.find(key);
				if (it == remap.end())
				{
					if (remap.size() >= 65535) return false;
					it = remap.insert(std::make_pair(key, static_cast<unsigned short>(remap.size()))).first;
					out.vertices.insert(out.vertices.end(), pos.begin() + vi * 3, pos.begin() + vi * 3 + 3);
					for (int c = 0; c < 3; c++) out.vertices.push_back(ni == 0xffffffffu ? 0.0f : normals[ni * 3 + c]);
				}
				idx.push_back(it->second);
			}
			std::vector<unsigned short>& dst = perMaterial[faceMaterial[f]];
			for (size_t k = 1; k + 1 < idx.size(); k++)
			{
				dst.push_back(idx[0]);
				dst.push_back(idx[k]);
				dst.push_back(idx[k + 1]);
			}
		}

		for (size_t m = 0; m < perMaterial.size(); m++)
		{
			out.subsetStart.push_back(static_cast<unsigned>(out.indices.size()));
			out.subsetTriangles.push_back(static_cast<unsigned>(perMaterial[m].size() / 3));
			out.indices.insert(out.indices.end(), perMaterial[m].begin(), perMaterial[m].end());
		}
		out.materials = materials;
		return true;
	}

	// 材質数; 面数; 面ごとの材質番号; Material{...}...(面数が1なら全面が同じ材質)
	bool ParseMaterialList(unsigned nFaces, std::vector<unsigned>& faceMaterial, std::vector<XFileMaterial>& materials)
	{
		unsigned nMaterials = 0, nIndices = 0;
		if (!ReadUInt(nMaterials) || !ReadUInt(nIndices)) return false;
		std::vector<unsigned> idx(nIndices);
		for (unsigned i = 0; i < nIndices; i++) if (!ReadUInt(idx[i])) return false;
		for (unsigned f = 0; f < nFaces && nIndices > 0; f++) faceMaterial[f] = idx[f < nIndices ? f : nIndices - 1];

		std::string type;
		bool bEnd = false;
		while (ReadBlockHead(type, bEnd) && !bEnd)
		{
			if (type == "Material")
			{
				XFileMaterial m;
				if (!ParseMaterial(m)) return false;
				materials.push_back(m);
			}
			else if (!SkipBlock()) return false;
		}
		return bEnd && materials.size() == nMaterials;
	}

	// Diffuse(4); Power; Specular(3); Emissive(3)。子ブロック(TextureFilename等)は読み飛ばす
	bool ParseMaterial(XFileMaterial& m)
	{
		for (int i = 0; i < 4; i++) if (!ReadFloat(m.diffuse[i])) return false;
		if (!ReadFloat(m.power)) return false;
		for (int i = 0; i < 3; i++) if (!ReadFloat(m.specular[i])) return false;
		for (int i = 0; i < 3; i++) if (!ReadFloat(m.emissive[i])) return false;

		std::string type;
		bool bEnd = false;
		while (ReadBlockHead(type, bEnd) && !bEnd)
		{
			if (!SkipBlock()) return false;
		}
		return bEnd;
	}

	// 法線数; 法線...; 面数; 面ごとの法線添字(頂点添字とは別の体系)
	bool ParseNormals(unsigned nFaces, std::vector<float>& normals, std::vector<std::vector<unsigned> >& normalFaces)
	{
		unsigned nNormals = 0, n = 0;
		if (!ReadUInt(nNormals)) return false;
		normals.resize(nNormals * 3);
		for (size_t i = 0; i < normals.size(); i++) if (!ReadFloat(normals[i])) return false;

		if (!ReadUInt(n) || n != nFaces) return false;
		normalFaces.resize(n);
		for (unsigned f = 0; f < n; f++)
		{
			unsigned cnt = 0;
			if (!ReadUInt(cnt)) return false;
			normalFaces[f].resize(cnt);
			for (unsigned k = 0; k < cnt; k++) if (!ReadUInt(normalFaces[f][k]) || normalFaces[f][k] >= nNormals) return false;
		}

		std::string t;
		return Next(t) && t == "}";
	}
};

#endif
