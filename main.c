	#include <stdio.h>
	#include <stdlib.h>
	#include <time.h>
	#include <mpi.h>

	void prefix_transformed_loops(int* in, int in_length, int** outp, int block_size);

	void prefix_sum_sequential(int* in, int in_length, int** outp);

	int main(int argc, char* argv[])
	{
		// MPI init
		int my_rank, p, source, dest, tag=0;
		
		MPI_Init(&argc, &argv);
		MPI_Comm_rank(MPI_COMM_WORLD, &my_rank);
		MPI_Comm_size(MPI_COMM_WORLD, &p);
		
		MPI_Status status;

		// Array init
		int* nums = NULL;
		int nums_size = 40;
		int block_size = nums_size / p; // assuming evenly distributable for simplicity
		
		// Receive buffer
		int* block_buffer = malloc(block_size * sizeof(int)); // have to allocate before scatter!! 

		if (my_rank == 0) // Root will generate the array of random nums
		{
			nums = (int*)malloc(nums_size*sizeof(int));

			srand(time(NULL));
			for (int i = 0; i < nums_size; i++)
				nums[i] = rand() % 10;
			
			for (int i = 0; i < nums_size; i++)
				printf(" %d ", nums[i]);
			printf("\n");
		}

		// Distribute array to other processors
		MPI_Scatter(
			nums,				// Address of array to send
			block_size,			// number of elements to send to each process
			MPI_INT,			// type of sent item
			block_buffer,		// Receive buffer
			block_size,			// number of elements to receive
			MPI_INT,			// type of recieved item
			0,					// root process rank
			MPI_COMM_WORLD
		 );

		// Step 1: Calculate sum of each block (parallel)
		int block_sum = 0;
		for (int i = 0; i < block_size; i++)
			block_sum += block_buffer[i];

		// Gather results to root
		int* block_sums = NULL;
		if (my_rank == 0)
			block_sums = malloc(p*sizeof(int));
		
		MPI_Gather(
			&block_sum,			// Address of data to send
			1,					// number of elements to send back (1 because sum)
			MPI_INT,			// type of sent item
			block_sums,			// receive buffer
			1,					// number of elements to receive
			MPI_INT,			// type of received item
			0,					// root process rank
			MPI_COMM_WORLD
		);

		// Step 2: Calculate prefix sum of block sums (sequential)
		int* block_prefix = NULL;
		if (my_rank == 0)
		{
			prefix_sum_sequential(block_sums, p, &block_prefix);
			
			for (int i = 0; i < p; i++)
				printf(" %d  ", block_prefix[i]);
			printf("\n");
		}

		// Step 3: Calculate prefix sum of blocks (parallel)
		int* prefix_sum_block = malloc(block_size*sizeof(int));	
		MPI_Scatter(
			block_prefix,			// Address of array to send
			1,						// each process gets the prefix sum of the sum of blocks
			MPI_INT,				// type of sent item
			prefix_sum_block,		// Receive buffer
			1,						// number of elements to receive
			MPI_INT,				// type of recieved item
			0,						// root process rank
			MPI_COMM_WORLD
		);

		// Calculate prefix sum for each block
		for (int i = 1; i < block_size; i++)
			prefix_sum_block[i] = prefix_sum_block[i-1] + block_buffer[i-1]; 

		// Output array
		int* output_parallel = NULL;	
		int* output_sequential = NULL;

		if (my_rank == 0)
		{
			output_parallel = malloc(nums_size*sizeof(int));
			output_sequential = malloc(nums_size*sizeof(int));
		}

		// Put array back together
		MPI_Gather(
			prefix_sum_block,
			block_size,
			MPI_INT,
			output_parallel,
			block_size,
			MPI_INT,
			0,
			MPI_COMM_WORLD	
		);
		
		if (my_rank == 0)
		{
			printf("\nparallel: \n");
			for (int i = 0; i < nums_size; i++)
				printf("%d ", output_parallel[i]);
			
			// Check
			prefix_sum_sequential(nums, nums_size, &output_sequential);

			for (int i = 0; i < nums_size; i++)
			{
				if (output_sequential[i] != output_parallel[i])
					printf("miss match at index: %d, got %d expected %d!\n", i, output_parallel[i], output_sequential[i]);
			}
			
			printf("\nsequential: \n");
			for (int i = 0; i < nums_size; i++)
				printf("%d ", output_sequential[i]);
	}
	// Cleanup
	MPI_Finalize();
	free(nums);
	free(output_parallel);
	free(output_sequential);

	return 0;
} 


void prefix_transformed_loops(int* in, int in_length, int** outp, int block_size) 
{
	int block_count = in_length / block_size; // Assumption for simplification in this 
						  // task: in_length % block_size == 0
	
	int* out = (int*)malloc(in_length*sizeof(int));
	int* block_sum = (int*)malloc(block_count*sizeof(int));
	int* block_prefix = (int*)malloc(block_count*sizeof(int));	  

	// 1st step:
	for(int block_id = 0; block_id < block_count; block_id++) 
	{
		int block_offset = block_size * block_id;
		block_sum[block_id] = 0;
	
		for(int i = 0; i < block_size; i++)
		block_sum[block_id] += in[block_offset + i];
	}


	// 2nd step:
	block_prefix[0] = 0;
	for(int block_id = 1; block_id < block_count; block_id++)
		block_prefix[block_id] = block_prefix[block_id-1] + block_sum[block_id-1];	


	// 3rd step:
	for(int block_id = 0; block_id < block_count; block_id++)
	{
		int block_offset = block_size * block_id;
		out[block_offset] = block_prefix[block_id];
	
		for(int i = 1; i < block_size; i++)
			out[block_offset + i] = out[block_offset + i - 1] + in[block_offset + i - 1];
	}	
	
	*outp = out;
	free(block_sum);
	free(block_prefix);
}

void prefix_sum_sequential(int* in, int in_length, int** outp)
{
	int* out = (int*)malloc(in_length*sizeof(int));
	out[0] = 0;

	for (int i = 1; i < in_length; i++)
		out[i] = out [i-1] + in[i-1];

	*outp = out;
}

