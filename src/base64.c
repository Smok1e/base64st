#include <types.h>
#include <allocator.h>

#include <wasm_simd128.h>

//================================================================

#define INTEGER_CEIL(x, base) ((x) % (base) == 0? (x): (x) + ((base) - (x) % (base)))

//================================================================

__attribute__((import_module("typst_env")))
extern void wasm_minimal_protocol_write_args_to_buffer(uint8_t* ptr);

__attribute__((import_module("typst_env")))
extern void wasm_minimal_protocol_send_result_to_host(const uint8_t* ptr, size_t length);

__u8x16 lookup_base64_8x16(__u8x16 input);

__attribute__((export_name("decode")))
int32_t decode(size_t input_size);

//================================================================

__u8x16 lookup_base64_8x16(__u8x16 input)
{
	__u8x16 ge_A = wasm_u8x16_ge(input, wasm_u8x16_splat('A'));
	__u8x16 le_Z = wasm_u8x16_le(input, wasm_u8x16_splat('Z'));
	__u8x16 range_A_to_Z = wasm_v128_and(wasm_i8x16_splat(-65), wasm_v128_and(ge_A, le_Z));
	
	__u8x16 ge_a = wasm_u8x16_ge(input, wasm_u8x16_splat('a'));
	__u8x16 le_z = wasm_u8x16_le(input, wasm_u8x16_splat('z'));
	__u8x16 range_a_to_z = wasm_v128_and(wasm_i8x16_splat(-71), wasm_v128_and(ge_a, le_z));
	
	__u8x16 ge_0 = wasm_u8x16_ge(input, wasm_u8x16_splat('0'));
	__u8x16 le_9 = wasm_u8x16_le(input, wasm_u8x16_splat('9'));
	__u8x16 range_0_to_9 = wasm_v128_and(wasm_i8x16_splat(4), wasm_v128_and(ge_0, le_9));
	
	__u8x16 eq_plus = wasm_i8x16_eq(input, wasm_u8x16_splat('+'));
	__u8x16 char_plus = wasm_v128_and(wasm_i8x16_splat(19), eq_plus);
	
	__u8x16 eq_slash = wasm_i8x16_eq(input, wasm_u8x16_splat('/'));
	__u8x16 char_slash = wasm_v128_and(wasm_i8x16_splat(16), eq_slash);

	const __u8x16 diff = wasm_v128_or(
		range_A_to_Z,
		wasm_v128_or(
			range_a_to_z,
			wasm_v128_or(
				range_0_to_9,
				wasm_v128_or(
					char_plus,
					char_slash
				)
			)
		)
	);
	
    return wasm_i8x16_add(input, diff);
}

int32_t decode(size_t input_size)
{
	allocator_reset();
	
	// Make sure we are able to read remaining input bytes into v128
	char* input_buffer = allocator_allocate(INTEGER_CEIL(input_size, 16));
	wasm_minimal_protocol_write_args_to_buffer((uint8_t*) input_buffer);
	
	while (input_size > 0 && input_buffer[input_size - 1] == '=')
		input_size--;

	if (!input_size)
	{
		char error_message[] = "invalid base64 string";
		wasm_minimal_protocol_send_result_to_host((uint8_t*) error_message, sizeof(error_message) - 1);
		
		return 1;
	}

	size_t output_size = 3 * input_size / 4;

	// Again, allocate spare bytes to process whole input as 16-byte batches
	uint8_t* output_buffer = (uint8_t*) allocator_allocate(INTEGER_CEIL(output_size, 12));
	uint8_t* curr_output = output_buffer;

	for (
		const char* input_end = input_buffer + input_size;
		input_buffer < input_end;
		input_buffer += 16, curr_output += 12
	)
	{
		__u8x16 digits_vector = lookup_base64_8x16(wasm_v128_load(input_buffer));
		uint8_t* digits = (uint8_t*) &digits_vector;
	
		curr_output[ 0] = (digits[ 0] << 2) | (digits[1]  >> 4);
		curr_output[ 1] = (digits[ 1] << 4) | (digits[2]  >> 2);
		curr_output[ 2] = (digits[ 2] << 6) |  digits[3];
		
		curr_output[ 3] = (digits[ 4] << 2) | (digits[5]  >> 4);
		curr_output[ 4] = (digits[ 5] << 4) | (digits[6]  >> 2);
		curr_output[ 5] = (digits[ 6] << 6) |  digits[7];
		
		curr_output[ 6] = (digits[ 8] << 2) | (digits[9]  >> 4);
		curr_output[ 7] = (digits[ 9] << 4) | (digits[10] >> 2);
		curr_output[ 8] = (digits[10] << 6) |  digits[11];
		
		curr_output[ 9] = (digits[12] << 2) | (digits[13] >> 4);
		curr_output[10] = (digits[13] << 4) | (digits[14] >> 2);
		curr_output[11] = (digits[14] << 6) |  digits[15];
	}
	
	wasm_minimal_protocol_send_result_to_host(output_buffer, output_size);
	return 0;
}

//================================================================   