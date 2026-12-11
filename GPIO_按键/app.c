/* GPIO button driver test application.
 * The driver returns one native int per state transition: 1=pressed, 0=released.
 */
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

int main(int argc, char **argv)
{
	const char *device = argc > 1 ? argv[1] : "/dev/imxaes_key";
	int fd;

	if (argc > 2) {
		fprintf(stderr, "Usage: %s [device]\n", argv[0]);
		return 2;
	}

	fd = open(device, O_RDONLY);
	if (fd < 0) {
		fprintf(stderr, "open %s: %s\n", device, strerror(errno));
		return 1;
	}

	printf("Reading %s; press Ctrl+C to quit.\n", device);
	for (;;) {
		int value;
		ssize_t n = read(fd, &value, sizeof(value));

		if (n < 0) {
			if (errno == EINTR)
				continue;
			fprintf(stderr, "read: %s\n", strerror(errno));
			close(fd);
			return 1;
		}
		if (n == 0) {
			fprintf(stderr, "driver returned EOF\n");
			close(fd);
			return 1;
		}
		if (n != sizeof(value)) {
			fprintf(stderr, "short read: %zd bytes\n", n);
			close(fd);
			return 1;
		}

		printf("Key %s (value=%d)\n", value ? "PRESSED" : "RELEASED", value);
		fflush(stdout);
	}
}
