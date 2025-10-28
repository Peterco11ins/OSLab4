// list/list.c
// Linked list implementation (C89 compatible)

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "list.h"

/* ----- helper required by header ----- */
node_t * getNode(elem value) {
  node_t *n = (node_t *)malloc(sizeof(node_t));
  if (!n) return NULL;
  n->value = value;
  n->next  = NULL;
  return n;
}

/* ----- alloc / free ----- */
list_t *list_alloc(void) {
  list_t *l = (list_t *)malloc(sizeof(list_t));
  if (!l) return NULL;
  l->head = NULL;
  return l;
}

void list_free(list_t *l) {
  node_t *cur, *next;
  if (!l) return;
  cur = l->head;
  while (cur) { next = cur->next; free(cur); cur = next; }
  free(l);
}

/* ----- debug / utility ----- */
void list_print(list_t *l) {
  node_t *cur;
  if (!l) { printf("(null list)\n"); return; }
  cur = l->head;
  while (cur) { printf("%d->", cur->value); cur = cur->next; }
  printf("NULL\n");
}

char * listToString(list_t *l) {
  char *buf = (char *)malloc(10024);
  char tbuf[32];
  node_t *cur;

  if (!buf) return NULL;
  buf[0] = '\0';

  cur = l ? l->head : NULL;
  while (cur) {
    sprintf(tbuf, "%d->", cur->value);
    strncat(buf, tbuf, 10023 - (int)strlen(buf));
    cur = cur->next;
  }
  strncat(buf, "NULL", 10023 - (int)strlen(buf));
  return buf;
}

int list_length(list_t *l) {
  int n = 0;
  node_t *cur;
  if (!l) return 0;
  cur = l->head;
  while (cur) { n++; cur = cur->next; }
  return n;
}

/* ----- adders ----- */
void list_add_to_front(list_t *l, elem value) {
  node_t *n;
  if (!l) return;
  n = getNode(value);
  if (!n) return;
  n->next = l->head;
  l->head = n;
}

void list_add_to_back(list_t *l, elem value) {
  node_t *n, *cur;
  if (!l) return;
  n = getNode(value);
  if (!n) return;

  if (!l->head) { l->head = n; return; }
  cur = l->head;
  while (cur->next) cur = cur->next;
  cur->next = n;
}

/* 1-based index:
   index <=0 or > len+1 => no change
   1 => front, len+1 => back, else insert before current node at index
*/
void list_add_at_index(list_t *l, elem value, int index) {
  int len, i;
  node_t *prev, *n;
  if (!l) return;

  len = list_length(l);
  if (index <= 0 || index > (len + 1)) return;

  if (index == 1)         { list_add_to_front(l, value); return; }
  if (index == len + 1)   { list_add_to_back(l, value);  return; }

  prev = l->head;
  for (i = 2; i < index; i++) prev = prev->next;

  n = getNode(value);
  if (!n) return;
  n->next = prev->next;
  prev->next = n;
}

/* ----- removers ----- */
elem list_remove_from_front(list_t *l) {
  node_t *h;
  elem v;
  if (!l || !l->head) return -1;
  h = l->head;
  v = h->value;
  l->head = h->next;
  free(h);
  return v;
}

elem list_remove_from_back(list_t *l) {
  node_t *cur, *prev;
  elem v;

  if (!l || !l->head) return -1;

  if (!l->head->next) {
    v = l->head->value;
    free(l->head);
    l->head = NULL;
    return v;
  }

  prev = l->head;
  cur  = l->head->next;
  while (cur->next) { prev = cur; cur = cur->next; }
  v = cur->value;
  prev->next = NULL;
  free(cur);
  return v;
}

/* 1-based; invalid => -1 */
elem list_remove_at_index(list_t *l, int index) {
  int len, i;
  node_t *prev, *victim;
  elem v;

  if (!l || !l->head) return -1;

  len = list_length(l);
  if (index <= 0 || index > len) return -1;

  if (index == 1) return list_remove_from_front(l);

  prev = l->head;
  for (i = 2; i < index; i++) prev = prev->next;

  victim = prev->next;
  v = victim->value;
  prev->next = victim->next;
  free(victim);
  return v;
}

/* ----- queries (1-based) ----- */
bool list_is_in(list_t *l, elem value) {
  node_t *cur;
  if (!l) return false;
  cur = l->head;
  while (cur) { if (cur->value == value) return true; cur = cur->next; }
  return false;
}

elem list_get_elem_at(list_t *l, int index) {
  node_t *cur;
  int i;
  if (!l || index <= 0) return -1;
  cur = l->head;
  for (i = 1; cur && i < index; i++) cur = cur->next;
  return cur ? cur->value : -1;
}

int list_get_index_of(list_t *l, elem value) {
  node_t *cur;
  int i = 1;
  if (!l) return -1;
  cur = l->head;
  while (cur) {
    if (cur->value == value) return i;
    cur = cur->next; i++;
  }
  return -1;
}