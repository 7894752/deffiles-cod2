/* Header of a compiled material file. */

#ifndef MODEL_MATERIAL_H
#define MODEL_MATERIAL_H

struct MaterialHeader {
	int tag;
	int version;
	unsigned short us8;
	unsigned short usA;
	int i0C;
	float f10;
	unsigned short us14;
	unsigned short us16;
	int i18;
	unsigned short us1C;
	unsigned short us1E;
	float f20;
	int surfaceFlags;
	int contents;
};

#endif
