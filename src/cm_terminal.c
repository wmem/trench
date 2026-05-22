/**
 * \file cm_terminal.c
 *
 * \brief Terminal interface.
 *
 * \internal
 * \par Modification history
 * - 1.00 2018-10-24 MeM : first create the file
 * \endinternal
 */

#include <stdio.h>
#include <string.h>
#include <stdarg.h>

#include "cm_def.h"
#include "cm_terminal.h"

/** \brief Move memory safety */
void *__memmove(void *dest, const void *src, uint32_t n)
{
    char *tmp = (char *)dest, *s = (char *)src;

    if (s < tmp && tmp < s + n) {
        tmp += n;
        s += n;

        while (n--) {
            *(--tmp) = *(--s);
        }
    } else {
        while (n--) {
            *tmp++ = *s++;
        }
    }

    return dest;
}

/**
 * \brief Initialize the terminal
 * \param[in] p_terminal : Pointer to the terminal memory
 * \param[in] p_info     : Pointer to the terminal config info
 * \param[in] p_arg      : Callback argument
 * \param[in] echo_mode  : Is echo input
 * \return None
 */
void cm_terminal_init(cm_terminal_t            *p_terminal,
                      const cm_terminal_info_t *p_info,
                      void                     *p_arg,
                      uint8_t                   echo_mode)
{
    p_terminal->p_info      = p_info;
    p_terminal->p_arg       = p_arg;
    p_terminal->echo_mode   = echo_mode;

    p_terminal->line          = p_info->p_recv_buf;
    p_terminal->line_cur_pos  = 0;
    p_terminal->line_position = 0;
    p_terminal->line_size     = p_info->recv_size;

    p_terminal->history_count   = 0;
    p_terminal->history_used    = 0;
    p_terminal->history_current = 0;
    if (p_info->his_size) {
        p_terminal->history_used = 1;
        cm_msg_queue_init(&p_terminal->msg_queue, p_info->p_history, p_info->his_size, 0);
    }

    p_terminal->prompt = p_info->prompt;
}

int cm_terminal_history_load_line(cm_terminal_t *p_terminal, const char *line)
{
    uint16_t len;

    if (!p_terminal || !line || !p_terminal->history_used) {
        return -1;
    }

    len = strcspn(line, "\r\n");
    if (len == 0) {
        return -1;
    }

    if (len >= p_terminal->line_size) {
        len = p_terminal->line_size - 1;
    }

    if (cm_msg_queue_pos_data_cmp(&p_terminal->msg_queue,
                                  cm_msg_queue_count(&p_terminal->msg_queue)-1,
                                  (void*)line,
                                  len)) {
        cm_msg_queue_push_force(&p_terminal->msg_queue, CM_NULL, line, len);
    }

    p_terminal->history_count = cm_msg_queue_count(&p_terminal->msg_queue);
    p_terminal->history_current = p_terminal->history_count;

    return 0;
}

/**
 * \brief Print info by terminal
 * \param[in] p_terminal: Pointer to the terminal memory
 * \param[in] format    : Print info format
* \return None
*/
void cm_terminal_print_ap(void *p_terminal, const char* format, va_list ap)
{
    int32_t ret;
    cm_terminal_t *p_terminal2 = (cm_terminal_t*)p_terminal;
    char *p_buf = p_terminal2->p_info->p_send_buf;

    ret = vsnprintf(p_buf, p_terminal2->p_info->send_size, format, ap);
    if (ret > 0) {
        int32_t i = 0;
        while(i < ret) {
            putchar(p_buf[i]);
            i++;
        }
    }
}

/**
 * \brief Print info by terminal
 * \param[in] p_terminal: Pointer to the terminal memory
 * \param[in] format    : Print info format
* \return None
*/
void cm_terminal_print(void *p_terminal, const char* format, ...)
{
    va_list args;
    va_start(args, format);
    cm_terminal_print_ap(p_terminal,format,args);
    va_end(args);
}

/** \brief Print history */
static void __print_history(cm_terminal_t *p_terminal)
{
    cm_terminal_print(p_terminal,"\033[2K\r");
    cm_terminal_print(p_terminal,"%s%s", p_terminal->prompt, p_terminal->line);
}

/** \brief Get the history record */
static int __get_history(cm_terminal_t *p_terminal, uint16_t his_pos)
{
    (void)his_pos;
    memset(p_terminal->line, 0, p_terminal->line_size);
    int ret = cm_msg_queue_pos_data(&p_terminal->msg_queue,
                                    p_terminal->history_current,
                                    p_terminal->line,
                                    p_terminal->line_size-1);
    if (ret > 0) {
        p_terminal->line_cur_pos = p_terminal->line_position = ret;

        return 0;
    }

    return -1;
}

/** \brief Save the history record */
static int __put_history(cm_terminal_t *p_terminal)
{
    if (p_terminal->line_position != 0 && p_terminal->history_used != 0) {
        if (cm_msg_queue_pos_data_cmp(&p_terminal->msg_queue,
                                      cm_msg_queue_count(&p_terminal->msg_queue)-1,
                                      p_terminal->line,
                                      p_terminal->line_position)) {
            cm_msg_queue_push_force(&p_terminal->msg_queue, CM_NULL, p_terminal->line, p_terminal->line_position);
        }
        p_terminal->history_count = cm_msg_queue_count(&p_terminal->msg_queue);
        p_terminal->history_current = p_terminal->history_count;
        return 0;
    }

    p_terminal->history_current = p_terminal->history_count;

    return -1;
}

/** \brief Auto complete */
static void __auto_complete(cm_terminal_t *p_terminal, char* prefix, uint16_t max)
{
    cm_terminal_print(p_terminal, "\n");
    if (p_terminal->p_info->pfn_complete) {
        p_terminal->p_info->pfn_complete(p_terminal->p_arg, prefix, max);
    }

    cm_terminal_print(p_terminal, "%s%s", p_terminal->prompt, prefix);
}

/**
 * \brief Terminal thread entry
 * \param[in] p_ter : Pointer to the terminal memory
 * \return None
 */
void* cm_terminal_thread(void *p_ter)
{
    uint8_t ch;
    cm_terminal_t *p_terminal = p_ter;
    cm_terminal_print(p_terminal, p_terminal->prompt);

    while (1)
    {
        ch = getchar();

        /*
            * handle control key
            * up key  : 0x1b 0x5b 0x41
            * down key: 0x1b 0x5b 0x42
            * right key:0x1b 0x5b 0x43
            * left key: 0x1b 0x5b 0x44
            */
        if (ch == 0x1b)
        {
            p_terminal->stat = CM_TERMINAL_STATE_WAIT_SPEC_KEY;
            continue;
        }
        else if (p_terminal->stat == CM_TERMINAL_STATE_WAIT_SPEC_KEY)
        {
            if (ch == 0x5b)
            {
                p_terminal->stat = CM_TERMINAL_STATE_WAIT_FUNC_KEY;
                continue;
            }

            p_terminal->stat = CM_TERMINAL_STATE_WAIT_NORMAL;
        }
        else if (p_terminal->stat == CM_TERMINAL_STATE_WAIT_FUNC_KEY)
        {
            p_terminal->stat = CM_TERMINAL_STATE_WAIT_NORMAL;

            if (ch == 0x41) /* up key */
            {
                if (p_terminal->history_used) {
                    /* prev history */
                    if (p_terminal->history_current > 0)
                        p_terminal->history_current --;
                    else
                    {
                        p_terminal->history_current = 0;
                        continue;
                    }

                    if (__get_history(p_terminal, p_terminal->history_current) == 0) {
                        __print_history(p_terminal);
                    }
                }
                continue;
            }
            else if (ch == 0x42) /* down key */
            {
                if (p_terminal->history_used) {
                    /* next history */
                    if (p_terminal->history_current < p_terminal->history_count - 1)
                        p_terminal->history_current ++;
                    else
                    {
                        /* set to the end of history */
                        if (p_terminal->history_count != 0)
                            p_terminal->history_current = p_terminal->history_count - 1;
                        else
                            continue;
                    }

                    if (__get_history(p_terminal, p_terminal->history_current) == 0) {
                        __print_history(p_terminal);
                    }
                }
                continue;
            }
            else if (ch == 0x44) /* left key */
            {
                if (p_terminal->line_cur_pos)
                {
                    cm_terminal_print(p_terminal,"\b");
                    p_terminal->line_cur_pos --;
                }

                continue;
            }
            else if (ch == 0x43) /* right key */
            {
                if (p_terminal->line_cur_pos < p_terminal->line_position)
                {
                    cm_terminal_print(p_terminal,"%c", p_terminal->line[p_terminal->line_cur_pos]);
                    p_terminal->line_cur_pos ++;
                }

                continue;
            }

        }

        /* handle CR key */
        if (ch == '\r')
        {
            uint8_t next = getchar();
            if (next == '\0') {
                ch = '\r'; /* linux telnet will issue '\0' */
            } else {
                ch = next;
            }
        }

        /* handle tab key */
        else if (ch == '\t')
        {
            int i;
            /* move the cursor to the beginning of line */
            for (i = 0; i < p_terminal->line_cur_pos; i++)
                cm_terminal_print(p_terminal,"\b");

            p_terminal->line[p_terminal->line_position] = 0;

            /* auto complete */
            __auto_complete(p_terminal, &p_terminal->line[0], p_terminal->line_size);
            /* re-calculate position */
            p_terminal->line_cur_pos = p_terminal->line_position = strlen(p_terminal->line);

            continue;
        }
        /* handle backspace key */
        else if (ch == 0x7f || ch == 0x08)
        {
            /* note that p_terminal->line_cur_pos >= 0 */
            if (p_terminal->line_cur_pos == 0)
                continue;

            p_terminal->line_position--;
            p_terminal->line_cur_pos--;

            if (p_terminal->line_position > p_terminal->line_cur_pos)
            {
                int i;

                __memmove(&p_terminal->line[p_terminal->line_cur_pos],
                            &p_terminal->line[p_terminal->line_cur_pos + 1],
                            p_terminal->line_position - p_terminal->line_cur_pos);
                p_terminal->line[p_terminal->line_position] = 0;

                cm_terminal_print(p_terminal,"\b%s  \b", &p_terminal->line[p_terminal->line_cur_pos]);

                /* move the cursor to the origin position */
                for (i = p_terminal->line_cur_pos; i <= p_terminal->line_position; i++)
                    cm_terminal_print(p_terminal,"\b");
            }
            else
            {
                cm_terminal_print(p_terminal,"\b \b");
                p_terminal->line[p_terminal->line_position] = 0;
            }

            continue;
        }

        /* handle end of line, break */
        if (ch == '\r' || ch == '\n')
        {
            if (p_terminal->history_used) {
                __put_history(p_terminal);
            }

            if (p_terminal->echo_mode) {
                cm_terminal_print(p_terminal, "\n");
            }
            p_terminal->p_info->pfn_line_handle(p_terminal->p_arg, p_terminal->line, p_terminal->line_position);

            cm_terminal_print(p_terminal, p_terminal->prompt);
            memset(p_terminal->line, 0, p_terminal->line_size);
            p_terminal->line_cur_pos = p_terminal->line_position = 0;
            continue;
        }

        /* it's a large line, discard it */
        if (p_terminal->line_position >= p_terminal->line_size)
            p_terminal->line_position = 0;

        /* normal character */
        if (p_terminal->line_cur_pos < p_terminal->line_position)
        {
            int i;

            __memmove(&p_terminal->line[p_terminal->line_cur_pos + 1],
                        &p_terminal->line[p_terminal->line_cur_pos],
                        p_terminal->line_position - p_terminal->line_cur_pos);
            p_terminal->line[p_terminal->line_cur_pos] = ch;
            if (p_terminal->echo_mode)
                cm_terminal_print(p_terminal, "%s", &p_terminal->line[p_terminal->line_cur_pos]);

            /* move the cursor to new position */
            for (i = p_terminal->line_cur_pos; i < p_terminal->line_position; i++)
                cm_terminal_print(p_terminal, "\b");
        }
        else
        {
            p_terminal->line[p_terminal->line_position] = ch;
            if (p_terminal->echo_mode)
                cm_terminal_print(p_terminal, "%c", ch);
        }

        ch = 0;
        p_terminal->line_position ++;
        p_terminal->line_cur_pos++;
        if (p_terminal->line_position >= p_terminal->line_size)
        {
            /* clear command line */
            p_terminal->line_position = 0;
            p_terminal->line_cur_pos = 0;
        }
    } /* end of device read */

    return NULL;
}

/* end file */
