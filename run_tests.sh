gcc -o run_tests tests/unity/tests_v1.c tests/unity/unity.c bibliotheque.c -I. -Itests/unity
./run_tests
rm run_tests

