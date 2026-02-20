#include <bits/posix2_lim.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <inttypes.h>
#include <sys/types.h>

#define BLOCK_SIZE 64
#define WORD_COUNT BLOCK_SIZE / 4


/* Initial working values */
const uint32_t ABCD[4] = { 0x67452301, 0xefcdab89, 
						   0x98badcfe, 0x10325476 };

static uint32_t s[] = {7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22,
                       5,  9, 14, 20, 5,  9, 14, 20, 5,  9, 14, 20, 5,  9, 14, 20,
                       4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23,
                       6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21};

static uint32_t K[] = {0xd76aa478, 0xe8c7b756, 0x242070db, 0xc1bdceee,
                       0xf57c0faf, 0x4787c62a, 0xa8304613, 0xfd469501,
                       0x698098d8, 0x8b44f7af, 0xffff5bb1, 0x895cd7be,
                       0x6b901122, 0xfd987193, 0xa679438e, 0x49b40821,
                       0xf61e2562, 0xc040b340, 0x265e5a51, 0xe9b6c7aa,
                       0xd62f105d, 0x02441453, 0xd8a1e681, 0xe7d3fbc8,
                       0x21e1cde6, 0xc33707d6, 0xf4d50d87, 0x455a14ed,
                       0xa9e3e905, 0xfcefa3f8, 0x676f02d9, 0x8d2a4c8a,
                       0xfffa3942, 0x8771f681, 0x6d9d6122, 0xfde5380c,
                       0xa4beea44, 0x4bdecfa9, 0xf6bb4b60, 0xbebfbc70,
                       0x289b7ec6, 0xeaa127fa, 0xd4ef3085, 0x04881d05,
                       0xd9d4d039, 0xe6db99e5, 0x1fa27cf8, 0xc4ac5665,
                       0xf4292244, 0x432aff97, 0xab9423a7, 0xfc93a039,
                       0x655b59c3, 0x8f0ccc92, 0xffeff47d, 0x85845dd1,
                       0x6fa87e4f, 0xfe2ce6e0, 0xa3014314, 0x4e0811a1,
                       0xf7537e82, 0xbd3af235, 0x2ad7d2bb, 0xeb86d391};

/* Convert an array of four bytes into an unsigned 32-bit integer. */
uint32_t bytes_to_int(const unsigned char* b) {
  return	((uint32_t)b[3] << 24) |
			((uint32_t)b[2] << 16) |
			((uint32_t)b[1] <<  8) |
			((uint32_t)b[0]);
}


typedef struct md5_context {
	uint32_t working_vars[4]; /*represents A, B, C, D in most documentation */
} md5_context;

void md5_init_ctx(md5_context* ctx) {
	for(int i = 0; i < 4; i++) {
		ctx->working_vars[i] =  ABCD[i];
	}
}

/* Debug function: prints a list of bytes. */
void print_bytes(const unsigned char* data, int n) {
	for(int i = 0; i < n; i++) {
		if(i % 8 == 0 && i > 0) printf("\n");
		printf("%02" PRIx8 " ",  data[i]);
	}
	printf("\n");
}

/* Debug function: prints a list of integers. */
void print_ints(uint32_t* data, int n) {
	for(int i = 0; i < n; i++) {
		if(i % 2 == 0 && i > 0) printf("\n");
		printf("%02" PRIx32 " ",  data[i]);
	}
	printf("\n");
}

/* Processes a 512-bit chunk of data, or 64 bytes */
void md5_process_block(md5_context* ctx, const unsigned char* data) {

	//print_bytes(data, BLOCK_SIZE);

	/*Convert input bytes to 32-bit words*/
	uint32_t idata[WORD_COUNT];
	for(int i = 0; i < WORD_COUNT; i++) {
		idata[i] = bytes_to_int(data + 4*i);
	}

	uint32_t a = ctx->working_vars[0], 
			 b = ctx->working_vars[1],
			 c = ctx->working_vars[2],
			 d = ctx->working_vars[3];

	for(uint32_t i = 0; i < 64; i++) {
		uint32_t F = 0; uint32_t g = 0;
		if(i <= 15) {
			F = (b & c) | (~b & d);
			g = i;
		} else if (i <= 31) {
			F = (d & b) | (c & ~d);
			g = (5*i + 1) % 16;
		} else if(i <= 47) {
			F = b ^ c ^ d;
			g = (3*i + 5) % 16;
		} else {
			F = c ^ (b | ~d);
			g = (7*i) % 16;
		}


		F = F + a + K[i] + idata[g];
		a = d;
		d = c;
		c = b;
		// Equivalent to b + leftrotate(F, s[i])
		// leftrotate shifts bit to the left while wrapping around.
		b = b + ((F << s[i]) | (F >> (32-s[i])));
	}

	ctx->working_vars[0] += a;
	ctx->working_vars[1] += b;
	ctx->working_vars[2] += c;
	ctx->working_vars[3] += d;
}

int main(int argc, char *argv[])
{
	md5_context ctx;
	md5_init_ctx(&ctx);


	int nblocks = 0;

	// Keep the last two blocks stored.
	// bl0 holds the most recent block.
    unsigned char bl0[BLOCK_SIZE];
	unsigned char bl1[BLOCK_SIZE];
	unsigned char* blocks[] = { bl0, bl1 };

	size_t blk_size = 0, readsz = sizeof(bl0);
	// fread 512 bits at a time
	while((blk_size = fread(blocks[0], sizeof(unsigned char), readsz, stdin)) == readsz) {
		if(nblocks > 0) {
			// Process the old block.
			md5_process_block(&ctx, blocks[1]);
		}

		// overwrite old block with new block
		unsigned char* tmp = blocks[1];
		blocks[1] = blocks[0];
		blocks[0] = tmp; 
		nblocks++;
	}

	// Insert padded 1 at the end of data
	blocks[0][blk_size] = 0x1 << 7;

	// Process old block, if necessary.
	if(nblocks > 0) {
		md5_process_block(&ctx, blocks[1]);
	}

	// Compute message length in bits.
	uint64_t msg_len = (uint64_t)((nblocks*(BLOCK_SIZE) + (blk_size))*8);

	// Where padded zeros should begin.
	// Note that when this equal BLOCK_SIZE (which is possible),
	// then memset below will write zero bytes, avoiding overflow.
	int zeroOffset = blk_size + 1;

	// Check if we need to use another block.
 	if(blk_size+1 > BLOCK_SIZE-8) {
		// Assign the rest of the block to zeros and process it.
		memset(blocks[0] + zeroOffset, 0x0, BLOCK_SIZE - zeroOffset);
		md5_process_block(&ctx, blocks[0]);
		memset(blocks[0], 0x0, BLOCK_SIZE-8);
	} else {
		// If we have space in the existing block, we must still clear the working buffer.
		memset(blocks[0] + zeroOffset, 0x0, BLOCK_SIZE - 8 - zeroOffset);
	} 

	// Iterate message length number, byte by byte, and place it in the message.
	// Encoding is little-endian
	for(int i = 0; i < 8; i++) {
		blocks[0][BLOCK_SIZE-8+i] = (uint8_t)(msg_len & 0xFF);
		msg_len = (msg_len >> 8);
	}

	md5_process_block(&ctx, blocks[0]);

	// Compute digest
	uint8_t digest[16];

	// Little-endian format
	for(unsigned int i = 0; i < 4; ++i){
        digest[(i * 4) + 0] = (uint8_t)((ctx.working_vars[i] & 0x000000FF));
        digest[(i * 4) + 1] = (uint8_t)((ctx.working_vars[i] & 0x0000FF00) >>  8);
        digest[(i * 4) + 2] = (uint8_t)((ctx.working_vars[i] & 0x00FF0000) >> 16);
        digest[(i * 4) + 3] = (uint8_t)((ctx.working_vars[i] & 0xFF000000) >> 24);
    }

	for(int i = 0; i < 16; i++) {
		printf("%02" PRIx8 "", digest[i]);
	}
	return 0;
}
