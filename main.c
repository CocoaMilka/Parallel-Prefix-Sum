#include <stdio.h>
#include <stdlib.h>
#include <mpi.h>

void prefix_transformed_loops(int* in, int in_length, int** outp, int block_size);

int main(int argc, char* argv[])
{
	// MPI init
	int my_rank, p, source, dest, tag=0;
	
	MPI_Init(&argc, &argv);
	MPI_Comm_rank(MPI_COMM_WORLD, &my_rank);
	MPI_Comm_size(MPI_COMM_WORLD, &p);

	MPI_Status status;

	// call prefix sum

	MPI_Finalize();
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
