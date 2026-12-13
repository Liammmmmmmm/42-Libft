/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   parse_png_header.c                                 :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: lilefebv <lilefebv@student.42lyon.fr>      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/06/12 10:01:15 by lilefebv          #+#    #+#             */
/*   Updated: 2025/06/13 16:40:27 by lilefebv         ###   ########lyon.fr   */
/*                                                                            */
/* ************************************************************************** */

#include "png_parser.h"

int	get_png_header(t_bin *bin, size_t *i)
{
	uint64_t	signature;

	if (read_uint64_move_little(bin, i, &signature) == -1)
		return (print_err_png("Error reading the png file"));
	if (signature != PNG_SIGNATURE)
		return (print_err_png("Wrong png signature"));
	return (0);
}

static int	free_chunk_ret(t_png_chunk *png_chunk)
{
	free(png_chunk->data);
	return (-1);
}

static int	check_ihdr(t_png_info *png)
{
	if (png->width == 0 || png->height == 0
		|| png->width > PNG_MAX_DIMENSION || png->height > PNG_MAX_DIMENSION)
		return (print_err_png("Unsupported png dimensions"));
	if (png->depth != 8)
		return (print_err_png("Unsupported png bit depth (only 8 bits)"));
	if (png->color_type != 0 && png->color_type != 2
		&& png->color_type != 4 && png->color_type != 6)
		return (print_err_png("Unsupported png color type"));
	if (png->compression != 0 || png->filter != 0)
		return (print_err_png("Invalid png compression or filter method"));
	if (png->interlace != 0)
		return (print_err_png("Interlaced png are not supported"));
	return (0);
}

static int	read_ihdr2(t_bin *chunk_data, size_t *y, t_png_info *png)
{
	if (read_uint8_move(chunk_data, y, &png->compression) == -1)
		return (-1);
	if (read_uint8_move(chunk_data, y, &png->filter) == -1)
		return (-1);
	if (read_uint8_move(chunk_data, y, &png->interlace) == -1)
		return (-1);
	return (0);
}

int	read_first_png_chunk(t_bin *bin, size_t *i, t_png_info *png)
{
	t_png_chunk	png_chunk;
	t_bin		chunk_data;
	size_t		y;

	y = 0;
	if (get_png_chunk(bin, i, &png_chunk) == -1)
		return (-1);
	chunk_data.size = png_chunk.data_length;
	chunk_data.data = png_chunk.data;
	if (!is_chunk_name(png_chunk.type_c, "IHDR"))
		return (free_chunk_ret(&png_chunk));
	if (read_uint32_move(&chunk_data, &y, &png->width) == -1)
		return (free_chunk_ret(&png_chunk));
	if (read_uint32_move(&chunk_data, &y, &png->height) == -1)
		return (free_chunk_ret(&png_chunk));
	if (read_uint8_move(&chunk_data, &y, &png->depth) == -1)
		return (free_chunk_ret(&png_chunk));
	if (read_uint8_move(&chunk_data, &y, &png->color_type) == -1)
		return (free_chunk_ret(&png_chunk));
	if (read_ihdr2(&chunk_data, &y, png) == -1)
		return (free_chunk_ret(&png_chunk));
	free(png_chunk.data);
	return (check_ihdr(png));
}
