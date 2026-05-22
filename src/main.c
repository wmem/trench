/**
 * \file main.c
 *
 * \brief Application entry
 *
 * \internal
 * \par Modification history
 * - 1.00 2022-04-15 MeM : first create the file
 * \endinternal
 */

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>
#include <pthread.h>
#include <fcntl.h>
#include <signal.h>
#include <stdlib.h>

#include "cm_def.h"
#include "cm_terminal.h"
#include "version.h"
#include "linux/types.h"

// GLobal context
typedef struct context {
   int fd_complete;
   int fd_run;
   int fd_log;
   char log_buf[4096];
   char history_path[512];
   char last_history[1024];
   uint16_t last_history_size;
   struct termios stdin_origin;
   int stdin_origin_valid;
} context_t;
static context_t g_context;

//------------------------------------------------------------------------------
// History file
//------------------------------------------------------------------------------
static void __history_last_update(const char *line, uint16_t size)
{
   if (size >= sizeof(g_context.last_history)) {
      size = sizeof(g_context.last_history) - 1;
   }

   memcpy(g_context.last_history, line, size);
   g_context.last_history[size] = 0;
   g_context.last_history_size = size;
}

static int __history_is_repeat_last(const char *line, uint16_t size)
{
   if (size != g_context.last_history_size) {
      return 0;
   }

   return memcmp(g_context.last_history, line, size) == 0;
}

static int __history_path_init(void)
{
   const char *home = getenv("HOME");
   int ret;

   if (!home || home[0] == 0) {
      return -1;
   }

   ret = snprintf(g_context.history_path,
                  sizeof(g_context.history_path),
                  "%s/.trench_history",
                  home);
   if (ret < 0 || ret >= (int)sizeof(g_context.history_path)) {
      g_context.history_path[0] = 0;
      return -1;
   }

   return 0;
}

static void __history_save_line(const char *line, uint16_t size)
{
   int fd;

   if (size == 0 || g_context.history_path[0] == 0) {
      return;
   }

   if (__history_is_repeat_last(line, size)) {
      return;
   }

   fd = open(g_context.history_path, O_WRONLY | O_CREAT | O_APPEND, 0600);
   if (fd < 0) {
      return;
   }

   if (write(fd, line, size) == size && write(fd, "\n", 1) == 1) {
      __history_last_update(line, size);
   }
   close(fd);
}

static void __history_load(cm_terminal_t *terminal)
{
   FILE *fp;
   char line[1024];
   uint16_t size;

   if (g_context.history_path[0] == 0) {
      return;
   }

   fp = fopen(g_context.history_path, "r");
   if (!fp) {
      return;
   }

   while (fgets(line, sizeof(line), fp)) {
      if (cm_terminal_history_load_line(terminal, line) == 0) {
         size = strcspn(line, "\r\n");
         __history_last_update(line, size);
      }
   }

   fclose(fp);
}

//------------------------------------------------------------------------------
// Shell thread
//------------------------------------------------------------------------------
static void __line_handle(void *handle, char* line, uint16_t size)
{
   (void)handle;
   if (size > 0) {
      line[size] = 0;
      if (write(g_context.fd_run, line, size+1) == size+1) {
         __history_save_line(line, size);
      }
      usleep(10000);
   }
}

// Complete driver param
typedef struct complete_param {
   uint64_t va;
   uint32_t len;
} complete_param_t;
static void __complete(void* p_arg, char* prefix, uint16_t max)
{
   (void)p_arg;
   (void)max;
   complete_param_t param = {(uint64_t)(size_t)prefix, strlen(prefix)+1};
   write(g_context.fd_complete, &param, sizeof(param));

   //Sleep for read thread print first
   usleep(10000);
}

static int __start_shell_thread(pthread_t* p_thread, const char* path)
{
   char temp[128];
   static cm_terminal_t terminal;
   static uint8_t __history_buf[1024];
   static uint8_t __recv_buf[1024];
   static uint8_t __send_buf[1024];
   static const cm_terminal_info_t __info = {
      .p_history       = __history_buf,
      .p_recv_buf      = __recv_buf,
      .p_send_buf      = __send_buf,
      .recv_size       = sizeof(__recv_buf),
      .send_size       = sizeof(__send_buf),
      .his_size        = sizeof(__history_buf),
      .prompt          = "trench>",
      .pfn_line_handle = __line_handle,
      .pfn_complete    = __complete,
   };

   snprintf(temp, sizeof(temp), "%s/run", path);
   g_context.fd_run      = open(temp, O_WRONLY);
   if (g_context.fd_run < 0) {
      printf("open %s/run failed\n", path);
      return -1;
   }

   snprintf(temp, sizeof(temp), "%s/complete", path);
   g_context.fd_complete = open(temp, O_WRONLY);
   if (g_context.fd_complete < 0) {
         printf("open %s/complete failed\n", path);
      return -1;
   }

   cm_terminal_init(&terminal, &__info, CM_NULL, 1);
   __history_load(&terminal);
   if (pthread_create(p_thread, NULL, cm_terminal_thread, &terminal) == 0) {
      return 0;
   }

   return -1;
}

//------------------------------------------------------------------------------
// Read log to print use stdout
//------------------------------------------------------------------------------
static void* __read_log_thread(void* p_arg)
{
   (void)p_arg;
   int ret;
   while (1) {

      lseek(g_context.fd_log, 0, SEEK_SET);
      ret = read(g_context.fd_log, g_context.log_buf, sizeof(g_context.log_buf)-1);
      if (ret <= 0) {
         continue;
      }

      g_context.log_buf[ret] = 0;
      puts(g_context.log_buf);
   }

   return NULL;
}

static int __start_read_thread(pthread_t* p_thread, const char* path)
{
   char temp[128];
   snprintf(temp, sizeof(temp), "%s/log", path);
   g_context.fd_log = open(temp, O_RDONLY);
   if (g_context.fd_log < 0) {
      printf("open %s failed\n", temp);
      return -1;
   }

   if (pthread_create(p_thread, NULL, __read_log_thread, NULL) == 0) {
      return 0;
   }
   return -1;
}

//------------------------------------------------------------------------------
// Main
//------------------------------------------------------------------------------
static void __stdin_restore(void)
{
   if (g_context.stdin_origin_valid) {
      tcsetattr(fileno(stdin), TCSANOW, &g_context.stdin_origin);
      g_context.stdin_origin_valid = 0;
   }
}

static void __signal_handle(int signo)
{
   __stdin_restore();
   signal(signo, SIG_DFL);
   raise(signo);
}

static int __signal_config(void)
{
   int signals[] = {SIGINT, SIGTERM, SIGHUP, SIGQUIT};
   size_t i;

   for (i = 0; i < CM_ARRAY_COUNT(signals); i++) {
      if (signal(signals[i], __signal_handle) == SIG_ERR) {
         return -1;
      }
   }

   return 0;
}

static int __stdin_config(void)
{
    struct termios config;

    if (tcgetattr(fileno(stdin), &g_context.stdin_origin) != 0) {
       return -1;
    }
    g_context.stdin_origin_valid = 1;
    atexit(__stdin_restore);

    config = g_context.stdin_origin;
    config.c_lflag &= ~(ECHO|ICANON);
    config.c_cc[VMIN]  = 1;
    config.c_cc[VTIME] = 0;
    if (tcsetattr(fileno(stdin), TCSANOW, &config) != 0) {
       __stdin_restore();
       return -1;
    }

    return 0;
}

static int __file_check(const char* path)
{
   char temp[128];

   snprintf(temp, sizeof(temp), "%s/log", path);
   if (access(temp, 0) != 0) {
      printf("Can`t access [%s]\n", temp);
      return -1;
   }

   snprintf(temp, sizeof(temp), "%s/run", path);
   if (access(temp, 0) != 0) {
      printf("Can`t access [%s]\n", temp);
      return -1;
   }

   snprintf(temp, sizeof(temp), "%s/complete", path);
   if (access(temp, 0) != 0) {
      printf("Can`t access [%s]\n", temp);
      return -1;
   }

   return 0;
}

static void __usage(const char* name)
{
   printf("Usage: %s <class_name>\n", name);
   printf("       %s --version\n", name);
   printf("       %s --help\n", name);
}

 int main(int argc, char* argv[])
 {
   pthread_t thread;
   char path[128];
   int ret;

   if (argc == 2 && strcmp(argv[1], "--version") == 0) {
      printf("trench.run %s\n", TRENCH_VERSION);
      return 0;
   }

   if (argc == 2 && strcmp(argv[1], "--help") == 0) {
      __usage(argv[0]);
      return 0;
   }

   if (argc != 2) {
      __usage(argv[0]);
      return -1;
   }

   //File check
   ret = snprintf(path, sizeof(path), "/sys/class/%s", argv[1]);
   if (ret < 0 || ret >= (int)sizeof(path)) {
      printf("class name is too long\n");
      return -1;
   }

   if (access(path, 0) != 0) {
      printf("Can`t access [%s]\n", path);
      return -1;
   }
   if (__file_check(path) != 0) {
      return -1;
   }

   __history_path_init();

   if (__signal_config() != 0) {
      printf("Trench signal config error\n");
      return -1;
   }

   if (__stdin_config() != 0) {
      printf("Trench stdin config error\n");
      return -1;
   }

   if (__start_read_thread(&thread, path) != 0) {
      printf("Trench start log read error\n");
      return -1;
   }
    if (__start_shell_thread(&thread, path) != 0) {
       printf("Trench start shell error\n");
       return -1;
    }

    pthread_join(thread, NULL);

    return 0;
 }

 /* end file */
