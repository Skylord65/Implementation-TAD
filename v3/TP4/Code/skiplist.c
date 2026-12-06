#include <stdlib.h>
#include <assert.h>

#include "skiplist.h"
#include "rng.h"

typedef struct s_Link Link;

typedef struct s_Node {
	Link* link;
	int value;
	int nblevel; 
} Node;

struct s_Link {
	Node* next;
	Node* prev;
};

struct s_SkipList {
	Node* sentinel;
	RNG rng;
	int size;
};

SkipList* skiplist_create(int nblevels) {
	SkipList* s = malloc(sizeof(SkipList) + sizeof(Node) + sizeof(Link) * nblevels);
	s->sentinel = (Node*)(s+1);
	s->sentinel->link = (Link*)(s->sentinel+1);
	s->sentinel->value = -1; // error value on sentinel
	s->rng = rng_initialize(0, nblevels);
	s->size = 0;
	s->sentinel->nblevel = nblevels;
	for (int i = 0; i<nblevels; i++) {
		s->sentinel->link[i].next = s->sentinel;
		s->sentinel->link[i].prev = s->sentinel;
	}
	return s;
}

void skiplist_delete(SkipList** d) {
	SkipList* s = *d;
	Node* p = s->sentinel->link[0].next;
	Node* temp;
	while (p!=s->sentinel) {
		temp = p->link[0].next;
		free(p);
		p = temp;
	}
	free(s);
}

SkipList* skiplist_remove(SkipList* d, int value) {
	Node* p = d->sentinel;
	int i = p->nblevel-1;
	while (i>=0) {
		if(p->link[i].next==d->sentinel || value < p->link[i].next->value) {
			i--;
		} else if (value > p->link[i].next->value) {
			p = p->link[i].next;
		} else {
			p = p->link[i].next;
			for (int j = 0; j<p->nblevel; j++) {
				p->link[j].next->link[j].prev = p->link[j].prev;
				p->link[j].prev->link[j].next = p->link[j].next;
			}
			free(p);
			d->size--;
			return d;
		}
	}
	return d;
}

void skiplist_map(const SkipList* d, ScanOperator f, void *user_data) {
	Node* p = d->sentinel->link[0].next;
	while (p!=d->sentinel) {
		f(p->value, user_data);
		p = p->link[0].next;
	}	
}

int skiplist_at(const SkipList* d, unsigned int i) {
	Node* p = d->sentinel->link[0].next;
	unsigned int id = 0;
	while (id<i) {
		p = p->link[0].next;
		id++;
	}
	return p->value;
}

unsigned int skiplist_size(const SkipList* d) {
	return d->size;
}

SkipList* skiplist_insert(SkipList* d, int value) {
	Node* p = d->sentinel->link[0].next;
	
	// exclure le doublon pour ne pas utiliser la rng
	while (p!=d->sentinel) {
		if (p->value == value) return d;
		p = p->link[0].next;
	}
	
	int nblevel = rng_get_value(&d->rng)+1;
	p = d->sentinel;
	Node* n = malloc(sizeof(Node)+sizeof(Link)*nblevel);
	n->link = (Link*) (n+1);
	n->nblevel = nblevel;
	n->value = value;
	int i = nblevel-1;
	
	while (i>=0) {
		if(p->link[i].next==d->sentinel || value < p->link[i].next->value) {
			n->link[i].next=p->link[i].next;
			n->link[i].prev=p;
			i--;
		} else if (value > p->link[i].next->value) {
			p = p->link[i].next;
		}
	}
	d->size++;

	for (int i = 0; i<nblevel; i++) {
		n->link[i].next->link[i].prev = n;
		n->link[i].prev->link[i].next = n;
	}

	return d;
}

bool skiplist_search(const SkipList* d, int value, unsigned int *nb_operations) {
	Node* p = d->sentinel;
	int i = p->nblevel-1;
	*nb_operations=1;
	while (i>=0) {
		if(p->link[i].next==d->sentinel || value < p->link[i].next->value) {
			i--;
		} else if (value > p->link[i].next->value) {
			p = p->link[i].next;
			(*nb_operations)++;
		} else {
			return true;
		}
	}
	return false;
}

struct s_SkipListIterator {
	SkipList* s;
	IteratorDirection d;
	Node* e;
};

SkipListIterator* skiplist_iterator_create(SkipList* d, IteratorDirection w) {
	SkipListIterator* i = malloc(sizeof(SkipListIterator));
	i->d = w;
	i->e = d->sentinel;
	i->s = d;
	return i;
}

void skiplist_iterator_delete(SkipListIterator** it) {
	free(*it);
}

SkipListIterator* skiplist_iterator_begin(SkipListIterator* it) {
	if (it->d==FORWARD_ITERATOR) it->e = it->s->sentinel->link[0].next;
	else it->e = it->s->sentinel->link[0].prev;
	return it;
}

bool skiplist_iterator_end(SkipListIterator* it) {
	return it->e==it->s->sentinel;
}

SkipListIterator* skiplist_iterator_next(SkipListIterator* it) {
	if (it->d==FORWARD_ITERATOR) it->e = it->e->link[0].next;
	else it->e = it->e->link[0].prev;
	return it;
}

int skiplist_iterator_value(SkipListIterator* it) {
	return it->e->value;
}