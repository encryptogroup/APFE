struct input {
	int a;
	int b;
};

#pragma spfe_private
int add(struct input x) {
	return x.a + x.b;
}

int count_over_threshold(int value, int counter) {
	return add({value, counter});
}

// %%writefile paper_example_c.c

// #pragma spfe_private
// int compare(int b) {
//   return b > 4096;
// }

// int increment(int a) {
//   return a + 1;
// }

// int count_over_threshold(int value, int counter) {
//   return compare(value) ? counter : increment(counter);
// }
