#include "woody.h"

static int	write_woody(const uint8_t *buf, size_t size)
{
	int		fd;
	ssize_t	written;

	fd = open("woody", O_CREAT | O_WRONLY | O_TRUNC, 0755);
	if (fd < 0)
	{
		printf_fd(2, "[ERROR] write_woody : open failed.\n");
		return (-1);
	}
	written = write(fd, buf, size);
	close(fd);
	if (written < 0 || (size_t)written != size)
	{
		printf_fd(2, "[ERROR] write_woody : write failed.\n");
		return (-1);
	}
	return (0);
}

int	main(int argc, char **argv)
{
	t_elf_info	*ctx;
	uint32_t	key[4];
	uint8_t		*out_buffer;
	size_t		out_size;

	if (argc < 2 || argc > 3)
	{
		printf_fd(2, "[ERROR] main : invalid number of arguments.\n\n");
		ft_printf("Usage : ./woody_woodpacker <binary> [key]\n");
		return (1);
	}
	ctx = parse_elf(argv[1]);
	if (ctx == NULL)
		return (1);
	if ((argc == 3 && !parse_key(argv[2], key))
		|| (argc == 2 && !randomize_key(key)))
	{
		free_elf_info(ctx);
		return (1);
	}
	out_buffer = NULL;
	out_size = 0;
	if (build_woody_buffer(ctx, key, &out_buffer, &out_size) < 0)
	{
		free_elf_info(ctx);
		return (1);
	}
	if (write_woody(out_buffer, out_size) < 0)
	{
		free(out_buffer);
		free_elf_info(ctx);
		return (1);
	}
	if (argc == 2)
		print_key(key);
	free(out_buffer);
	free_elf_info(ctx);
	return (0);
}