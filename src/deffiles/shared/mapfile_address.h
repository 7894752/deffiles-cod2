/* Source lines and functions resolved from a linker map. */

#ifndef CONVERTER_MAPFILE_ADDRESS_H
#define CONVERTER_MAPFILE_ADDRESS_H

struct LineAddress {
	const char *file;
	unsigned address;
	int number;
	LineAddress *next;

	/*
	=============
	LineAddress::LineAddress
	=============
	*/
	LineAddress( LineAddress *head ) {
		next = head;
	}

	/*
	=============
	LineAddress::~LineAddress
	=============
	*/
	~LineAddress() {
		delete next;
	}
};

struct FunctionAddress {
	const char *object;
	unsigned address;
	const char *name;
	FunctionAddress *next;

	/*
	=============
	FunctionAddress::FunctionAddress
	=============
	*/
	FunctionAddress( FunctionAddress *head ) {
		next = head;
	}

	/*
	=============
	FunctionAddress::~FunctionAddress
	=============
	*/
	~FunctionAddress() {
		delete next;
	}
};

#endif
