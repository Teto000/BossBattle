//===================================================
//
// mac用画像デコード(stb_imageでRGBA8に展開する)
// Author : Claude Code
//
//===================================================

//----------------------
// インクルード
//----------------------
#define STB_IMAGE_IMPLEMENTATION
#include "third_party/stb_image.h"
#include <vector>

//================================
// 画像ファイルをRGBA8へデコードする(行は反転しない。D3Dのv=0が先頭行)
//================================
bool PlatformDecodeImage(const char* path, int& w, int& h, std::vector<unsigned char>& rgba)
{
	int n = 0;
	unsigned char* pPixels = stbi_load(path, &w, &h, &n, 4);
	if (pPixels == nullptr)
	{
		return false;
	}

	rgba.assign(pPixels, pPixels + static_cast<size_t>(w) * h * 4);
	stbi_image_free(pPixels);
	return true;
}
