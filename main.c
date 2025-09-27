#include <stdio.h> 

int main() { 
    int a = 15;
    int b = 7;

    int sum_result = add(a, b); 
    printf("%d + %d = %d\n", a, b, sum_result); 
    
    int diff_result = subtract(a, b); 
    printf("%d - %d = %d\n", a, b, diff_result);
    
    return 0; 
}