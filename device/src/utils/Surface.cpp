#include "utils/Surface.h"
#include <cstring>

Surface::Surface()
	: mWidth(52),
	  mHeight(16),
	  mData(NULL) {
	const int size = mWidth * mHeight * 3;
	mData = new uint8_t[size];
	memset(mData, 0, size);
}

Surface::Surface(int width, int height)
	: mWidth(width),
	  mHeight(height),
	  mData(NULL) {
	const int size = mWidth * mHeight * 3;
	mData = new uint8_t[size];
	memset(mData, 0, size);
}

Surface::Surface(int width, int height, const Color& bgColor)
	: mWidth(width),
	  mHeight(height),
	  mData(NULL) {
	const int size = mWidth * mHeight * 3;
	mData = new uint8_t[size];
	fill(bgColor);
}

Surface::~Surface() {
	delete[] mData;
	mData = NULL;
}

void Surface::setPixel(int x, int y, const Color& color) {
	if (x < 0 || x >= mWidth || y < 0 || y >= mHeight) {
		return;
	}

	const int index = (y * mWidth + x) * 3;
	mData[index + 0] = color.r;
	mData[index + 1] = color.g;
	mData[index + 2] = color.b;
}

Color Surface::getPixel(int x, int y) const {
	if (x < 0 || x >= mWidth || y < 0 || y >= mHeight) {
		return Color();
	}

	const int index = (y * mWidth + x) * 3;
	return Color(mData[index + 0], mData[index + 1], mData[index + 2]);
}

void Surface::clear() {
	memset(mData, 0, mWidth * mHeight * 3);
}

void Surface::clear(const Color& color) {
	fill(color);
}

void Surface::fill(const Color& color) {
	for (int i = 0; i < mWidth * mHeight; ++i) {
		mData[i * 3 + 0] = color.r;
		mData[i * 3 + 1] = color.g;
		mData[i * 3 + 2] = color.b;
	}
}

void Surface::extractRGB(std::vector<uint8_t>& outData) const {
	outData.resize(mWidth * mHeight * 3);
	int outIndex = 0;
	for (int i = 0; i < mWidth * mHeight; ++i) {
		outData[outIndex++] = mData[i * 3 + 0];
		outData[outIndex++] = mData[i * 3 + 1];
		outData[outIndex++] = mData[i * 3 + 2];
	}
}
