#include "functional.h"
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

void for_each(void (*func)(void *), array_t list)
{
	(void)func;
	(void)list;

	for (int i = 0; i < list.len; i++) {
	void *l = (char *)list.data + i * list.elem_size;
		(*func)(l);
	}
}

array_t map(void (*func)(void *, void *),
			int new_list_elem_size,
			void (*new_list_destructor)(void *),
			array_t list)
{	(void)func;
	(void)new_list_elem_size;
	(void)new_list_destructor;
	(void)list;

	array_t new_list;

	new_list.elem_size = new_list_elem_size;
	new_list.destructor = new_list_destructor;
	new_list.len = list.len;

	new_list.data = malloc(list.len * new_list_elem_size);

	for	(int i = 0; i < list.len; ++i) {
		void *nl = (char *)new_list.data + i * new_list_elem_size;
		void *ol = (char *)list.data + i * list.elem_size;
		func(nl, ol);
	}

	if (list.destructor) {
		for (int i = 0; i < list.len; i++) {
			void *element = (char *)list.data + i * list.elem_size;
			list.destructor(element);
		}
		free(list.data);
	}

	return new_list;
}

array_t filter(boolean(*func)(void *), array_t list)
{
	(void)func;
	(void)list;

	int count = 0;
	char *temp = (char *)malloc(sizeof(char) * list.len);

	for (int i = 0; i < list.len; i++) {
		void *element = (char *)list.data + i * list.elem_size;
		temp[i] = func(element);
	if (temp[i])
		count++;
	}

	array_t new_list;
	new_list.data = malloc(list.elem_size * count);
	new_list.len = count;
	new_list.destructor = list.destructor;
	new_list.elem_size = list.elem_size;

	int i, j;
	for (i = 0, j = 0; i < list.len; i++) {
		if (temp[i]) {
			void *src_ele = (char *)list.data + i * list.elem_size;
			void *dest_ele = (char *)new_list.data + j * list.elem_size;
			memcpy(dest_ele, src_ele, list.elem_size);
			j++;
		}
	}

	free(temp);
	free(list.data);

	return new_list;
}

void *reduce(void (*func)(void *, void *), void *acc, array_t list)
{
	(void)func;
	(void)acc;
	(void)list;

	char *l = (char *)list.data;
	for (int i = 0; i < list.len; i++) {
		(*func)(acc, l);
		l += list.elem_size;
	}

	return acc;
}

void for_each_multiple(void(*func)(void **), int varg_c, ...)
{
	(void)func;
	(void)varg_c;

	va_list list;
	va_start(list, varg_c);

	array_t collect[varg_c];
	int min_length = 0;

	for (int idx = 0; idx < varg_c; idx++) {
		collect[idx] = va_arg(list, array_t);
		if (idx == 0 || collect[idx].len < min_length)
			min_length = collect[idx].len;
	}

	va_end(list);

	int element = collect[0].elem_size;
	for (int j = 0; j < min_length; j++) {
		void **e_size = malloc(sizeof(*e_size) * varg_c);
		for (int s = 0; s < varg_c; s++) {
			e_size[s] = malloc(element);
			memcpy(e_size[s], collect[s].data + j * element, element);
		}
		(*func)(e_size);
		for (int p = 0; p < varg_c; p++)
			free(e_size[p]);
		free(e_size);
	}
}

array_t map_multiple(void (*func)(void *, void **),
					 int new_list_elem_size,
					 void (*new_list_destructor)(void *),
					 int varg_c, ...)
{
	(void)func;
	(void)new_list_elem_size;
	(void)new_list_destructor;
	(void)varg_c;

	va_list args;
	va_start(args, varg_c);

	array_t ar[varg_c];
	int min_len = BIG_ENOUGH;

	for (int i = 0; i < varg_c; i++) {
		ar[i] = va_arg(args, array_t);
		if (min_len > ar[i].len)
			min_len = ar[i].len;
	}

	va_end(args);

	array_t new_L;
	new_L.data = malloc(new_list_elem_size * min_len);
	new_L.len = min_len;
	new_L.destructor = new_list_destructor;
	new_L.elem_size = new_list_elem_size;

	for (int i = 0; i < min_len; i++) {
		void **elems = malloc(sizeof(*elems) * varg_c);
		for (int j = 0; j < varg_c; j++) {
			int element = ar[j].elem_size;
			elems[j] = malloc(element);
			memcpy(elems[j], ar[j].data + i * element, element);
		}
		(*func)(new_L.data + i * new_list_elem_size, elems);
		for (int p = 0; p < varg_c; p++)
			free(elems[p]);
		free(elems);
	}

	return new_L;
}

void *reduce_multiple(void(*func)(void *, void **), void *acc, int varg_c, ...)
{
	(void)func;
	(void)acc;
	(void)varg_c;

	va_list lists;
	va_start(lists, varg_c);

	array_t array[varg_c];
	int min_len = BIG_ENOUGH;

	for (int i = 0; i < varg_c; i++) {
		array[i] = va_arg(lists, array_t);
		if (min_len > array[i].len)
			min_len = array[i].len;
	}

	va_end(lists);

	for (int i = 0; i < min_len; i++) {
		void **elem = malloc(sizeof(*elem) * varg_c);
		for (int j = 0; j < varg_c; j++)
			elem[j] = (char *)array[j].data + i * array[j].elem_size;
		func(acc, elem);
		free(elem);
	}
	return acc;
}
