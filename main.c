#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <errno.h>
#include <getopt.h>
#include <stddef.h>
#include <libinput.h>
#include <libudev.h>
#include <fcntl.h>
#include <poll.h>
#include "config.h"

/* Global variables */
static struct libinput *li = NULL;
static int running = 1;
static int verbose = 0;
static int daemon_mode = 0;

/* libinput interface functions */
static int open_restricted(const char *path, int flags, void *user_data) {
  (void)user_data; /* Suppress unused parameter warning */
  int fd = open(path, flags);
  return fd < 0 ? -errno : fd;
}

static void close_restricted(int fd, void *user_data) {
  (void)user_data; /* Suppress unused parameter warning */
  close(fd);
}

/* Signal handler for graceful shutdown */
static void signal_handler(int sig) {
  printf("\nReceived signal %d, shutting down...\n", sig);
  running = 0;
}

/* Execute command */
static int execute_command(const char *command) {
  pid_t pid;
  int status;

  printf("Executing: %s\n", command);

  pid = fork();
  if (pid == 0) {
    /* Child process */
    execl("/bin/sh", "sh", "-c", command, (char *)NULL);
    exit(1);
  } else if (pid > 0) {
    /* Parent process */
    waitpid(pid, &status, 0);
    return WEXITSTATUS(status);
  } else {
    /* Fork failed */
    perror("fork");
    return -1;
  }
}

/* Process keyboard key press event */
static void process_key_press(uint32_t key_code) {
  const key_handler_t *handler;

  if (verbose) {
    printf("Key pressed: %d\n", key_code);
  }

  handler = find_key_handler(key_code);
  if (handler) {
    execute_command(handler->command);
  }
}

/* Main event loop */
static int event_loop(void) {
  struct pollfd fds;
  int ret;

  fds.fd = libinput_get_fd(li);
  fds.events = POLLIN;
  fds.revents = 0;

  while (running) {
    ret = poll(&fds, 1, 1000); /* 1 second timeout */

    if (ret < 0) {
      if (errno == EINTR) {
        continue;
      }
      perror("poll");
      return -1;
    }

    if (ret == 0) {
      /* Timeout - continue */
      continue;
    }

    if (fds.revents & POLLIN) {
      ret = libinput_dispatch(li);
      if (ret != 0) {
        fprintf(stderr, "libinput_dispatch failed: %s\n", strerror(-ret));
        return -1;
      }

      struct libinput_event *event;
      while ((event = libinput_get_event(li)) != NULL) {
        enum libinput_event_type type = libinput_event_get_type(event);

        /* Only process keyboard key events */
        if (type == LIBINPUT_EVENT_KEYBOARD_KEY) {
          struct libinput_event_keyboard *kbd_event = libinput_event_get_keyboard_event(event);
          enum libinput_key_state key_state = libinput_event_keyboard_get_key_state(kbd_event);
          uint32_t key_code = libinput_event_keyboard_get_key(kbd_event);

          /* Only process key press events, not key release */
          if (key_state == LIBINPUT_KEY_STATE_PRESSED) {
            process_key_press(key_code);
          }
        }

        libinput_event_destroy(event);
      }
    }
  }

  return 0;
}

/* Initialize libinput */
static int init_libinput(void) {
  struct udev *udev;
  int ret;

  udev = udev_new();
  if (!udev) {
    fprintf(stderr, "Failed to create udev context\n");
    return -1;
  }

  printf("Creating libinput context...\n");
  /* Use proper interface functions */
  struct libinput_interface interface = {
    .open_restricted = open_restricted,
    .close_restricted = close_restricted,
  };
  li = libinput_udev_create_context(&interface, NULL, udev);
  if (!li) {
    fprintf(stderr, "Failed to create libinput context\n");
    fprintf(stderr, "Error details:\n");
    fprintf(stderr, "- udev context: %p\n", udev);
    fprintf(stderr, "- This usually means:\n");
    fprintf(stderr, "  1. Missing permissions (try running with sudo or add user to input group)\n");
    fprintf(stderr, "  2. No input devices available\n");
    fprintf(stderr, "  3. Running in a container without proper device access\n");
    fprintf(stderr, "  4. libinput library issues\n");
    udev_unref(udev);
    return -1;
  }

  printf("Successfully created libinput context\n");

  /* Try different seat assignments */
  printf("Trying to assign seat 'seat0'...\n");
  ret = libinput_udev_assign_seat(li, "seat0");
  if (ret != 0) {
    fprintf(stderr, "Failed to assign seat 'seat0': %s\n", strerror(-ret));

    /* Try without specifying seat */
    printf("Trying to assign seat (NULL)...\n");
    ret = libinput_udev_assign_seat(li, NULL);
    if (ret != 0) {
      fprintf(stderr, "Failed to assign seat (NULL): %s\n", strerror(-ret));
      libinput_unref(li);
      udev_unref(udev);
      return -1;
    } else {
      printf("Successfully assigned seat (NULL)\n");
    }
  } else {
    printf("Successfully assigned seat 'seat0'\n");
  }

  udev_unref(udev);
  return 0;
}

/* Print usage information */
static void print_usage(const char *progname) {
  printf("Usage: %s [OPTIONS]\n", progname);
  printf("Options:\n");
  printf("  -v, --verbose    Enable verbose output\n");
  printf("  -d, --daemon     Run as daemon\n");
  printf("  -h, --help       Show this help\n");
}

/* Main function */
int main(int argc, char *argv[]) {
  int opt;
  int ret;

  /* Parse command line arguments */
  while ((opt = getopt(argc, argv, "vdh")) != -1) {
    switch (opt) {
      case 'v':
        verbose = 1;
        break;
      case 'd':
        daemon_mode = 1;
        break;
      case 'h':
        print_usage(argv[0]);
        return 0;
      default:
        print_usage(argv[0]);
        return 1;
    }
  }

  /* Initialize simple configuration */
  verbose = 0;
  daemon_mode = 0;

  /* Set up signal handlers */
  signal(SIGINT, signal_handler);
  signal(SIGTERM, signal_handler);

  /* Initialize libinput */
  if (init_libinput() != 0) {
    fprintf(stderr, "Failed to initialize libinput\n");
    fprintf(stderr, "Please check permissions and try again\n");
    return 1;
  }

  printf("Keyboard listener started\n");
  printf("Listening for %zu keys: ", KEY_HANDLERS_COUNT);
  for (size_t i = 0; i < KEY_HANDLERS_COUNT; i++) {
    printf("%d", key_handlers[i].key_code);
    if (i < KEY_HANDLERS_COUNT - 1) printf(", ");
  }
  printf("\n");
  if (verbose) {
    printf("Verbose mode enabled\n");
  }

  /* Run event loop */
  ret = event_loop();

  /* Cleanup */
  if (li) {
    libinput_unref(li);
  }

  printf("Keyboard listener stopped\n");
  return ret;
}
