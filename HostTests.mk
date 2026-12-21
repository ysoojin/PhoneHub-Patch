CC ?= cc
.PHONY: test
test:
	@mkdir -p .test-build
	$(CC) -std=c11 -Wall -Wextra -Werror tests/test_policy.c -o .test-build/test_policy
	.test-build/test_policy
