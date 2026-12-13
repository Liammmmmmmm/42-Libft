/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   read_deflate.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: lilefebv <lilefebv@student.42lyon.fr>      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/06/13 11:05:56 by lilefebv          #+#    #+#             */
/*   Updated: 2025/10/22 15:22:08 by lilefebv         ###   ########lyon.fr   */
/*                                                                            */
/* ************************************************************************** */

#include "png_parser.h"

/**
 * This file contains the knowledge of god.
 * From now, only me, god and an expert of the deflate compression can
 * understand what's appening here.
 * Here lie the sacred rites of Huffman and the dark art of bit peeking.
 * Proceed with reverence. And breakpoints.
 * 
 * According to the ancient lore of RFC 1951:
 * And on the 8th day, He said: "Let there be bitstreams," and lo, chaos was
 * born.
 * Good Luck brave warrior — abandon hope, ye who decode here.
 */

static int	free_tables_and_data(char *err, t_huffman_lookup_entry *table_lit,
	t_huffman_lookup_entry *table_dist, t_uchar *data)
{
	free(table_lit);
	free(table_dist);
	free(data);
	return (print_err_png(err));
}

static int	reading_loop(t_bit_stream *stream,
	t_huffman_lookup_entry *table_lit, t_huffman_lookup_entry *table_dist,
	t_bin_cursor *out_buf)
{
	uint8_t	bfinal;
	uint8_t	btype;
	int		ret;

	bfinal = 0;
	ret = 0;
	while (bfinal == 0 && ret == 0)
	{
		bfinal = read_bits(stream, 1);
		btype = read_bits(stream, 2);
		ret = -1;
		if (btype == 0)
			ret = handle_stored_block(stream, out_buf);
		else if (btype == 1)
			ret = handle_fixed_huffman_block(stream, out_buf, table_lit,
					table_dist);
		else if (btype == 2)
			ret = handle_dynamic_huffman_block(stream, out_buf, table_lit,
					table_dist);
	}
	if (ret == -1 || out_buf->cursor != out_buf->data.size)
		return (free_tables_and_data("Invalid or truncated png image data",
				table_lit, table_dist, out_buf->data.data));
	return (0);
}

t_rgba	*decoded_to_rgba(t_png_info *infos, t_bin_cursor *out_buf)
{
	const int		bpp = get_bytes_per_pixel(infos->color_type, infos->depth);
	const uint32_t	stride = 1 + infos->width * bpp;
	t_rgba			*res;

	if (bpp == -1)
	{
		free(out_buf->data.data);
		print_err_png("Unsupported color type or bit depth");
		return (NULL);
	}
	if (apply_png_filter(out_buf->data.data, infos, bpp, stride) == -1)
	{
		free(out_buf->data.data);
		return (NULL);
	}
	res = extract_rgba(out_buf->data.data, infos, bpp, stride);
	free(out_buf->data.data);
	if (!res)
		print_err_png(PNG_ERROR_MEM);
	return (res);
}

int	read_deflate_headers(t_bit_stream *stream, t_png_info *infos,
	t_image *img)
{
	t_bin_cursor			out_buf;
	t_huffman_lookup_entry	*table_lit;
	t_huffman_lookup_entry	*table_dist;
	const int				bytes_per_line = \
	calculate_scanline_bytes(infos->width, infos->depth, infos->color_type);

	if (bytes_per_line < 0)
		return (print_err_png("Unsupported color type"));
	out_buf.cursor = 0;
	out_buf.data.size = (size_t)infos->height * (1 + bytes_per_line);
	out_buf.data.data = malloc(out_buf.data.size);
	table_lit = malloc((1 << MAX_LOOKUP_BITS) * sizeof(t_huffman_lookup_entry));
	table_dist = malloc((1 << MAX_LOOKUP_BITS) * sizeof(t_huffman_lookup_entry))
		;
	if (!table_lit || !table_dist || !out_buf.data.data)
		return (free_tables_and_data(PNG_ERROR_MEM, table_lit, table_dist,
				out_buf.data.data));
	if (reading_loop(stream, table_lit, table_dist, &out_buf) == -1)
		return (-1);
	free(table_lit);
	free(table_dist);
	img->rgba = decoded_to_rgba(infos, &out_buf);
	if (!img->rgba)
		return (-1);
	return (0);
}
