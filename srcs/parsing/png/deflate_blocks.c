/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   deflate_blocks.c                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: lilefebv <lilefebv@student.42lyon.fr>      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/13 12:00:00 by lilefebv          #+#    #+#             */
/*   Updated: 2026/12/13 12:00:00 by lilefebv         ###   ########lyon.fr   */
/*                                                                            */
/* ************************************************************************** */

#include "png_parser.h"

/**
 * Stored (uncompressed) deflate block, RFC 1951 section 3.2.4:
 * skip to the next byte boundary, then LEN, NLEN (one's complement of LEN)
 * and LEN raw bytes.
 */
int	handle_stored_block(t_bit_stream *stream, t_bin_cursor *out)
{
	uint32_t	len;
	uint32_t	tmp;

	consume_bits(stream, stream->bits_remaining % 8);
	len = read_bits(stream, 16);
	tmp = read_bits(stream, 16);
	if (len == 0xFFFFFFFF || tmp == 0xFFFFFFFF || (len ^ 0xFFFF) != tmp)
		return (print_err_png("Invalid stored deflate block"));
	if (out->cursor + len > out->data.size)
		return (print_err_png("Corrupted png"));
	while (len--)
	{
		tmp = read_bits(stream, 8);
		if (tmp == 0xFFFFFFFF)
			return (print_err_png("Truncated stored deflate block"));
		out->data.data[out->cursor++] = (uint8_t)tmp;
	}
	return (0);
}

/**
 * Fixed Huffman code lengths, RFC 1951 section 3.2.6.
 * 288 literal/length codes followed by 32 distance codes.
 */
static void	fill_fixed_code_lengths(uint8_t *lengths)
{
	int	i;

	i = -1;
	while (++i < FIXED_NUM_LIT + FIXED_NUM_DIST)
	{
		if (i < 144)
			lengths[i] = 8;
		else if (i < 256)
			lengths[i] = 9;
		else if (i < 280)
			lengths[i] = 7;
		else if (i < FIXED_NUM_LIT)
			lengths[i] = 8;
		else
			lengths[i] = 5;
	}
}

int	handle_fixed_huffman_block(t_bit_stream *stream, t_bin_cursor *out_buf,
	t_huffman_lookup_entry *table_lit, t_huffman_lookup_entry *table_dist)
{
	uint8_t			lengths[FIXED_NUM_LIT + FIXED_NUM_DIST];
	uint16_t		codes[FIXED_NUM_LIT + FIXED_NUM_DIST];
	t_huffman_table	table;

	fill_fixed_code_lengths(lengths);
	table.hlit = (t_huffman_data){.code_lengths = lengths, .codes = codes,
		.num_symbols = FIXED_NUM_LIT, .table = table_lit};
	table.hdist = (t_huffman_data){.code_lengths = lengths + FIXED_NUM_LIT,
		.codes = codes + FIXED_NUM_LIT, .num_symbols = FIXED_NUM_DIST,
		.table = table_dist};
	generate_huffman_codes(table.hlit.code_lengths, table.hlit.codes,
		table.hlit.num_symbols, MAX_CODE_LENGTH_DATA);
	generate_huffman_codes(table.hdist.code_lengths, table.hdist.codes,
		table.hdist.num_symbols, MAX_CODE_LENGTH_DATA);
	build_huffman_lookup_table(&table.hlit);
	build_huffman_lookup_table(&table.hdist);
	if (decompress_huffman_data(stream, &table, out_buf) == -1)
		return (print_err_png("Failed to decompress fixed Huffman data"));
	return (0);
}
