#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "skiplist.h"
#include "rng.h"

/**
 *	@defgroup SkipListTest Test program for SkipList Implantation
 *  @brief Definition of the SkipList type and operators
 *  @{
 */

/** Print a usage message for this program.
 
 @code{.unparsed}
 $skiplisttest -id num
 where id is :
 	c : construct and print the skiplist with data read from file ../Test/test_files/construct_num.txt
 	s : construct the skiplist with data read from file ../Test/test_files/construct_num.txt and search elements from file test_files/search_num..txt
 		Print statistics about the searches.
 	i : construct the skiplist with data read from file ../Test/test_files/construct_num.txt and search, using an iterator, elements read from file test_files/search_num.txt
 		Print statistics about the searches.
 	r : construct the skiplist with data read from file test_files/construct_num.txt, remove values read from file test_files/remove_num.txt and print the list in reverse order
 
 and num is the file number for input.
 @endcode
 */
void usage(const char *command) {
	printf("usage : %s -id num\n", command);
	printf("where id is :\n");
	printf("\tc : construct and print the skiplist with data read from file test_files/construct_num.txt\n");
	printf("\ts : construct the skiplist with data read from file test_files/construct_num.txt and search elements from file test_files/search_num..txt\n\t\tPrint statistics about the searches.\n");
	printf("\ti : construct the skiplist with data read from file test_files/construct_num.txt and search, using an iterator, elements read from file test_files/search_num.txt\n\t\tPrint statistics about the searches.\n");
	printf("\tr : construct the skiplist with data read from file test_files/construct_num.txt, remove values read from file test_files/remove_num.txt and print the list in reverse order\n");
	printf("and num is the file number for input\n");
}

/** Return the filename associated with the action to perform and the number of a test.
 
 @param action Describe the action associated with the file to load. Must be one of "construct" "search" or "remove"
 @param filenumber Number of the file to load. Corresponds to the number of the test to perform.
 @return fileame  in a relative form
 
 @code{.c}
 char *filename = gettestfilename("construct", 2);
 @endcode
 will set filename to @code{.c}"../Test/test_files/construct_2.txt"@endcode
 
 */
char *gettestfilename(const char *action, int numtest) {
	const char *testdir ="../Test/test_files/";
	int l = strlen(testdir) + strlen(action) + strlen("_xxx.txt");
	char *name = malloc(l*sizeof(char));
	sprintf(name, "%s%s_%d.txt", testdir, action, numtest);
	return name;
}

int read_int(FILE* input) {
  int v;
  int r = fscanf(input,"%d", &v);
  if (r == 1) {
    return v;
  }
  perror("Unable to read int from input file\n");
  abort();
}

unsigned int read_uint(FILE* input) {
  unsigned int v;
  int r = fscanf(input,"%u", &v);
  if (r == 1) {
    return v;
  }
  perror("Unable to read uint from input file\n");
  abort();
}

/** Build a list corresponding to the fiven file number.
 */
SkipList* buildlist(int num) {
	SkipList* d;
	FILE *input;
	
	char *constructfromfile = gettestfilename("construct", num);
	input = fopen(constructfromfile, "r");
	if (input!=NULL) {
		d = skiplist_create(read_uint(input));
		unsigned int nb_values = read_uint(input);
		for (unsigned int i=0;i< nb_values; ++i) {
			d = skiplist_insert(d, read_int(input));
		}
	} else {
		printf("Unable to open file %s\n", constructfromfile);
		free(constructfromfile);
		exit (1);
	}
	free(constructfromfile);
	fclose(input);
	return d;
}

/*----------------------------------------------------------------------------------------------*/

/** Exercice 1.
 	Programming and test of skiplist construction.
 */

void print_skiplist(int v, void* env) {
	fprintf(env, "%d ", v);
}

void test_construction(int num){
	SkipList* d = buildlist(num);
	printf("Skiplist (%d)\n", skiplist_size(d));
	skiplist_map(d, print_skiplist, stdout);
	skiplist_delete(&d);
	printf("\n");
}

/** Exercice 2.
 Programming and test of skiplist search operator.
 */
void test_search(int num){
	SkipList* d = buildlist(num);

	FILE *input;
	
	char *constructfromfile = gettestfilename("search", num);
	input = fopen(constructfromfile, "r");
	if (input!=NULL) {
		unsigned int size = read_uint(input), found=0, not_found=0, min, max, mean=0;
		for (unsigned int i = 0; i<size; i++) {
			
			unsigned int op;
			int v = read_int(input);
			bool state = skiplist_search(d,v, &op);
			printf("%u -> %s\n", v, state?"true":"false");
			state?found++:not_found++;
			if (i==0) {
				min = max = op;
			} else {
				if(min>op) min = op;
				if (max<op) max = op;
			}
			mean+=op;
		}
		mean = mean/size;
		printf("Statistics : \n	Size of the list : %u\nSearch %u values :\n	Found %u\n	Not found %u\n	Min number of operations : %u\n	Max number of operations : %u\n	Mean number of operations : %u\n",
			 skiplist_size(d), size, found, not_found, min, max, mean);
	} else {
		printf("Unable to open file %s\n", constructfromfile);
		free(constructfromfile);
		exit (1);
	}
	free(constructfromfile);
	fclose(input);
	skiplist_delete(&d);
}

/** Exercice 3.
 Programming and test of naïve search operator using iterators.
 */
void test_search_iterator(int num){
	SkipList* d = buildlist(num);
	SkipListIterator* it = skiplist_iterator_create(d, FORWARD_ITERATOR);

	FILE *input;
	
	char *constructfromfile = gettestfilename("search", num);
	input = fopen(constructfromfile, "r");
	if (input!=NULL) {
		unsigned int size = read_uint(input), found=0, not_found=0, min, max, mean=0;
		for (unsigned int i = 0; i<size; i++) {
			
			unsigned int op = 1;
			int v = read_int(input);
			bool state = false;

			it = skiplist_iterator_begin(it);

			while(!skiplist_iterator_end(it)) {
				if(skiplist_iterator_value(it)==v) {
					state = true;
					break;
				}
				it = skiplist_iterator_next(it);
				if(!skiplist_iterator_end(it)) op++;
			}
			printf("%u -> %s\n", v, state?"true":"false");
			state?found++:not_found++;
			if (i==0) {
				min = max = op;
			} else {
				if(min>op) min = op;
				if (max<op) max = op;
			}
			mean+=op;
		}
		mean = mean/size;
		printf("Statistics : \n	Size of the list : %u\nSearch %u values :\n	Found %u\n	Not found %u\n	Min number of operations : %u\n	Max number of operations : %u\n	Mean number of operations : %u\n",
			 skiplist_size(d), size, found, not_found, min, max, mean);
	} else {
		printf("Unable to open file %s\n", constructfromfile);
		free(constructfromfile);
		exit (1);
	}
	free(constructfromfile);
	fclose(input);
	skiplist_iterator_delete(&it);
	skiplist_delete(&d);
}

/** Exercice 4.
 Programming and test of skiplist remove operator.
 */
void test_remove(int num){
	SkipList* d = buildlist(num);
	
	FILE *input;
	
	char *constructfromfile = gettestfilename("remove", num);
	input = fopen(constructfromfile, "r");
	if (input!=NULL) {
		unsigned int size = read_uint(input);
		for (unsigned int i = 0; i<size; i++) {
			
			int v = read_int(input);
			
			skiplist_remove(d, v);
		}
		
		SkipListIterator* it = skiplist_iterator_create(d, BACKWARD_ITERATOR);
		
		it = skiplist_iterator_begin(it);
		printf("Skiplist (%u)\n", skiplist_size(d));

		while(!skiplist_iterator_end(it)) {
			printf("%d ", skiplist_iterator_value(it));
			it = skiplist_iterator_next(it);
		}
		printf("\n");

		skiplist_iterator_delete(&it);

	} else {
		printf("Unable to open file %s\n", constructfromfile);
		free(constructfromfile);
		exit (1);
	}
	free(constructfromfile);
	fclose(input);
	skiplist_delete(&d);
}

/** Function you ca use to generate dataset for testing.
 */
void generate(int nbvalues);


int main(int argc, const char *argv[]){
	if (argc < 3) {
		usage(argv[0]);
		return 1;
	}
	switch (argv[1][1]) {
		case 'c' :
			test_construction(atoi(argv[2]));
			break;
		case 's' :
			test_search(atoi(argv[2]));
			break;
		case 'i' :
			test_search_iterator(atoi(argv[2]));
			break;
		case 'r' :
			test_remove(atoi(argv[2]));
			break;
		case 'g' :
			generate(atoi(argv[2]));
			break;
		default :
			usage(argv[0]);
			return 1;
	}
	return 0;
}


/* Generates a set of test files for a given number of value. */

void generate(int nbvalues){
	FILE *output;
	int depth;
	int maxvalue;
	output = fopen("construct.txt", "w");
	srand(nbvalues);
	depth = rand()%16;
	maxvalue = rand()%10 * nbvalues;
	fprintf(output, "%d\n%d\n", depth, nbvalues);
	for (int i=0; i< nbvalues; ++i) {
		fprintf(output, "%d\n", rand()%maxvalue);
	}
	fclose(output);
	output = fopen("search.txt", "w");
	srand(rand());
	nbvalues *= depth/4;
	fprintf(output, "%d\n", nbvalues);
	for (int i=0; i< nbvalues; ++i) {
		fprintf(output, "%d\n", rand()%maxvalue);
	}
	fclose(output);
}


/** @} */

/**
 @mainpage
 @section TP45 Implantation du TAD Listes à raccourci.
 @subsection SkipLists SkipLists
 Les listes à raccourcis, nommées SkipLists, sont une alternative aux arbres de
 recherche équilibrés que nous verrons dans la suite du cours.
 
 Inventées par William Pugh en 1902, elles reposent sur une structure de données
 linéaire construite de manière probabiliste.
 Les opérations de dictionnaire définies sur les listes à raccourcis sont simples à
 programmer, élégantes, et l’aspect probabiliste permet de démontrer une complexité
 moyenne en O(log(N)) au lieu des O(N) inhérents aux structures linéaires.
 
 Toutefois, l’aspect probabiliste de la structure de données ne permet pas d’assurer
 la complexité en pire cas, comme on pourra le faire sur les arbres équilibrés, mais
 donne, en pratique, une structure extrêmement efficace (la probabilité de construire
 une structure non efficace étant très faible). Nous ne ferons pas de démonstration
 ici, et il ne vous est pas demandé d’en effectuer une, les étudiants curieux
 pourront se rapporter à leur cours de complexité et à l’analyse fournie dans
 l’article de William Pugh, accessible sur Moodle et sur la <a href="https://dl.acm.org/citation.cfm?id=78977"> bibliothèque ACM</a>.
 
 @note \anchor WP-skiplist-1990 William Pugh, <a href="https://dl.acm.org/citation.cfm?id=78977">Skip lists : a probabilistic alternative to balanced trees</a> in Communications of the ACM, June 1990, 33(6) 668-676
 
 @subsection Objectifs Objectifs du TP
 - Implantation du TAD SkipList
 - Implantation d'un itérateur sur une SkipList
 - Comparaison empirique des opérations de dictionnaires sur les SkipList et en utilisant un itérateur.
 
 */
