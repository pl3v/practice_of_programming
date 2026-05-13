/*
 * Operations:
 * csv config
 * parse line
 * parse file
 * get field [col][row]
 * -- cool if mapping (i.e. string to index)
 *
 *  Resources:
 *  I own FILE
 *  You own parsed buffer
 *
 *  Errors:
 *  Return error
 */
#define PROFILER 1

#include <cstdio>
#include <cstdlib>
#include <cassert>
#include <cstdint>
#include <cstring>

// #include "os_clock.cpp"
// #include "profiler.cpp"

typedef char u8;
typedef uint32_t u32;
typedef int s32;

struct Buffer {
	u8 *data;
	u32 size;
	u32 capacity;
};

s32 append_buffer(Buffer *b, u32 size, void* item) {
	if (b->size+size > b->capacity) {
		b->capacity = b->capacity*1.5;
		b->data = (u8 *) realloc(b->data, b->capacity);
		if (b->data == NULL) {
			return 1;
		}
	}
	memcpy(b->data+b->size, item, size);
	b->size += size;
	return 0;
}

#define AppendBuffer(buf, value) \
	append_buffer((buf), (u32)sizeof(value), &(value))

struct Csv {
	char separator;

	u32 num_cols;
	u32 num_rows;

	Buffer field_offsets;
	Buffer csv_data;
};

s32 init_csv_config(Csv* c, char separator) {
	c->separator = separator;

	c->num_cols = 0;
	c->num_rows = 0;

	c->field_offsets.data = (u8 *) malloc(sizeof(u8)*100);
	c->field_offsets.capacity = 100;
	c->field_offsets.size = 0;
	// NOTE: pre insert first field
	u32 zero = 0;
	AppendBuffer(&c->field_offsets, zero);

	c->csv_data.data = (u8 *) malloc(sizeof(u8)*100);
	c->csv_data.capacity = 100;
	c->csv_data.size = 0;

	return 0;
}

s32 parse_line(Csv *csv, FILE* fp) {
	assert(fp != NULL && csv != NULL && csv->field_offsets.data != NULL);

	char ch;
	u32 field_size = 0;
	u32 n_cols = 0;
	s32 error;
	while ((ch = fgetc(fp)) != EOF) {
		if (ch == csv->separator || ch == '\n') {
			char nil = '\0';
			error = AppendBuffer(&csv->csv_data, nil);
			if (error != 0) {
				return error;
			}

			++field_size;
			error = AppendBuffer(&csv->field_offsets, csv->csv_data.size);
			if (error != 0) {
				return error;
			}

			if (ch == csv->separator) {
				++n_cols;
				continue;
			}else if (ch == '\n') {
				break;
			}
		}
		
		error = AppendBuffer(&csv->csv_data, ch);
		if (error) {
			return error;
		}

		++field_size;
	}

	if (csv->num_cols == 0) {
		csv->num_cols = n_cols;
	}

	++csv->num_rows;

	return 0;
}

s32 parse_csv(Csv* csv, FILE* fp) {
	// TimeFunction;
	char ch;
	while ((ch = fgetc(fp)) != EOF) {
		ungetc(ch, fp);
		s32 error = parse_line(csv, fp);
		if (error != 0) {
			return error;
		}
	}
	return 0;
}

u8* get_field(Csv* c, u32 row, u32 col) {
	u32 row_off = row * (c->num_cols+1);
	u32 field_off = ((u32*) c->field_offsets.data)[row_off + col];
	return c->csv_data.data + field_off;
}

void print_line(Csv *c, u32 row) {
	u8* f;
	for (u32 i = 0; i < c->num_cols; i++) {
		f = get_field(c, row, i);
		printf("%s", f);
		printf("%c ", c->separator);
	}
	f = get_field(c, row, c->num_cols);
	printf("%s", f);
	printf("\n");
}

void print_csv(Csv *c) {
	// TimeFunction;
	for (u32 i = 0; i < c->num_rows; i++) {
		print_line(c, i);
	}
}

int main(int argc, char* argv[]){
	Csv csv;
	init_csv_config(&csv, ',');
	
	FILE* fp = fopen(argv[1], "r");

	// BeginProfiler;
	parse_csv(&csv, fp);
	print_csv(&csv);
	// EndPrintProfiler;

	fclose(fp);
	
	return EXIT_SUCCESS;
}

// ProfilerEndOfCompilationUnit;
