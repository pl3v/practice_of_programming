#include <cstdlib>
#include <cstdio>
#include <cstring>

enum { NOMEM = -2 };
static char *line = NULL;
static char *sline = NULL;
static int maxline = 0;
static char **field = NULL;
static int maxfield = 0;
static int nfield = 0;

static char fieldsep[] = ",";

static void reset(){
	maxline = maxfield = nfield = 0;

	free(line);
	free(sline);
	free(field);
	line = sline = NULL;
	field = NULL;
}

// NOTE: Book checks for \r\n so it needs FILE* to peek the char after \r
static int endofline(FILE* fin, char c) {
	return c == '\n';
}

static char* avdquoted(char *p) {
	int i,j;
	for (i = j = 0; p[j] != '\0'; i++, j++) {
		if (p[j] == '"' && p[++j] != '"') {
			int k = strcspn(p+j, fieldsep);
			memmove(p+i, p+j, k);
			i += k;
			j += k;
			break;
		}
		p[i] = p[j];
	}
	p[i] = '\0';
	return p+j;
}

static int split() {
	char *p, **newf;
	char *sepp; // ptr to tmp separator
	int sepc;  // tmp separator char
	
	nfield = 0;
	if (line[0] == '\0') {
		return 0;	
	}

	strcpy(sline, line);
	p = sline;

	do {
		if (nfield >= maxfield) {
			maxfield *= 2;
			// NOTE: reason for tmp newf is so that reset() can free mem later
			newf = (char **) realloc(field, maxfield);
			if (newf == NULL) {
				return NOMEM;
			}
			field = newf;
		}

		if (*p == '"') {
			sepp = avdquoted(++p);
		} else {
			sepp = p + strcspn(p, fieldsep);
		}

		sepc = sepp[0];
		sepp[0] = '\0';
		field[nfield++] = p;
		p = sepp + 1;

	} while (sepc == ',');

	return nfield;
}

char *csvgetline(FILE* fin){
	int i,c;
	char *newl, *news;

	// Init mem
	if (line == NULL) {
		maxline = maxfield = 1;

		line = (char *) malloc(sizeof(char));
		sline = (char *) malloc(sizeof(char));
		field = (char **) malloc(maxfield*sizeof(field[0]));

		if (line == NULL || sline == NULL || field == NULL) {
			reset();
			return NULL;
		}
	}

	// Get line
	for (i = 0; ((c=fgetc(fin)) != EOF) && !endofline(fin,c); i++) {
		if (i == maxline - 1) {
			maxline *= 2;
			// NOTE: reason for tmp newl,news is so that reset() can free mem later
			newl = (char *) realloc(line, maxline);
			news = (char *) realloc(sline, maxline);
			if (newl == NULL || news == NULL) {
				reset();
				return NULL;
			}
			line = newl;
			sline = news;
		}

		line[i] = c;
	}

	line[i] = '\0';

	if (split() == NOMEM) {
		reset();
		return NULL;
	}

	return (c == EOF && i == 0) ? NULL : line;
}

char *csvfield (int n){
	if (n < 0 || nfield <= n) {
		return NULL;
	}
	return field[n];
}

int csvnfield(void){
	return nfield;
}

int main(void) {
	int i;
	char *line;

	while ((line = csvgetline(stdin)) != NULL) {
		printf("line = '%s'\n", line);
		for (i = 0; i < csvnfield(); i++) {
			printf("field[%d] = '%s'\n", i, csvfield(i));
		}
	}

	return 0;
}
