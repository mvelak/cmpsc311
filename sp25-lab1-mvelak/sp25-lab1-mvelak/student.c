/* Author:
   Pennstate ID:
   Date:
    */



/***
 *      ______ .___  ___. .______     _______.  ______              ____    __   __
 *     /      ||   \/   | |   _  \   /       | /      |            |___ \  /_ | /_ |
 *    |  ,----'|  \  /  | |  |_)  | |   (----`|  ,----'              __) |  | |  | |
 *    |  |     |  |\/|  | |   ___/   \   \    |  |                  |__ <   | |  | |
 *    |  `----.|  |  |  | |  |   .----)   |   |  `----.             ___) |  | |  | |
 *     \______||__|  |__| | _|   |_______/     \______|            |____/   |_|  |_|
 *
 */

#include "student.h"
#include <stdbool.h>


// Takes an array of integers and the length of the array as input, and returns the smallest positve integer in the array. Return 0 otherwise
int smallest_pos(int *array, int length) {
	int smallest = array[0];

    for (int i=0; i<length; i++) {
    	if (array[i] < smallest) {
    		smallest = array[i];
      	}
    }

    return smallest;
}

// Takes an array of integers, the length of the array and integer k as input, and returns the sum of the integers mod k in the array.
int sum_modulo(int *array, int length, int k)  {
	int sum = 0;

    for (int i=0; i<length; i++) {
    	if (array[i] < 0) {
        	sum += -(k + array[i])
    	}
        else {
        	sum += array[i];
        }
    }

    return sum % k;
}


//  Rotates the values of a, b, and c once in a clockwise direction.
void rotate(int *a, int *b, int *c){
    int t = *a;

    *a = *b;
    *b = *c;
    *c = t;
	}

// Sorts an array in descending order
void sort(int *array, int length){
  	int t;
    // Basic selection sort
	for (int i=0; i<length; i++) {
          for (int j=i+1; j<length, j++) {
	          if (array[j] > array[i]) {
	            t = array[i];
	            array[i] = array[j];
	            array[j] = t;
	          }
          }
	}
}

//Takes an apartment number (int) and returns:
//0 if the apartment belongs to Building 0 (0-99),
//1 if it belongs to Building 1 (100-199),
//2 if it belongs to building 2 (200-299)
//-1 for invalid apartment numbers (outside 0-299).
int find_building(int apartmentNumber){
	if (apartmentNumber >= 0 && apartmentNumber <= 99) {
    	return 0
    }
    else if (apartmentNumber <= 199) {
      	return 1
    }
    else if (apartmentNumber <= 299) {
    	return 2
    }
    else {
      	return -1
    }
}


// Takes an array of integers and the length of the array as input and cubes every positive element of the array that is an Armstrong number.
int pow_helper(int num, int pow) {
	  int res = 1;

      while (pow > 0) {
        res *= num;
        pow -= 1;
      }

	  return res;
}

void cube_armstrongs(int *array, int length) {
  	int cur_num, num_digits, cur_digit, sum;

	for (int i=0; i<length; i++) {
          cur_num = array[i];
          num_digits = 0;
          // Find the number of digits in the current number
          while (cur_num > 0) {
            	cur_num = cur_num / 10;
                num_digits += 1;
          }
          // Determine if the current number is an Armstrong number or not
          cur_num = array[i]
          sum = 0;
          while (cur_num > 0) {
            	cur_digit = cur_num % 10;
              	cur_num = cur_num / 10;
          		sum += pow_helper(cur_digit, num_digits);
          }
          if (array[i] == sum) {
            array[i] = pow_helper(array[i], 3);
          }
    }
}


//Take an array of integers and length of the array as input and double every spy number of that array
void double_spy(int *array, int length){
	int cur_num, cur_digit, sum, product;

	for (int i=0; i<length; i++) {
		cur_num = array[i];
        sum = 0
		product = 0;
        // Use the current digit in the product/sum calculation
		while (cur_num > 0) {
			cur_digit = cur_num % 10;
			cur_num = cur_num / 10;
			sum += cur_digit;
            product *= cur_digit;
		}
		if (product == sum) {
			array[i] = array[i] * 2;
		}
	}
}

//Take a number and return its second bit from the right in its binary form
int second_bit(int num){
  	int bin;

    if (num < 0) {
      num = -num
    }
    // 0 and 1 are base cases
    if (num < 2) {
      	return 0;
	}
	while (num > 1) {
      	bin = num % 2;
      	num = num / 2;
	}
    return bin;
}

/*CWD /home/cmpsc311/Desktop/Labs/Test Labs/Lab1 */
