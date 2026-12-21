struct input {
	int a;
	int b;
};

#pragma spfe_private
int add(struct input x) {
	return x.a ^ x.b;
}

int count_over_threshold(int value, int counter) {
	return add({value, counter});
}
