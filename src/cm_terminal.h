/**
 * \file cm_terminal.h
 *
 * \brief Terminal interface.
 * 
 * \internal
 * \par Modification history
 * - 1.00 2018-10-24 MeM : first create the file
 * \endinternal
 */

#ifndef __CM_TERMINAL_H_
#define __CM_TERMINAL_H_

#include "stdint.h"
#include "stdarg.h"
#include "cm_msg_queue.h"

/**
 * \brief Callback to handle line data
 * \param[in] p_arg: Callback argument
 * \param[in] line : Pointer to the data line
 * \param[in] size : Data size
 * \return None
 */
typedef void (*cm_terminal_line_t)(void* p_arg, char* line, uint16_t size);

/**
 * \brief Callback to handle complete
 * \param[in] p_arg  : Callback argument
 * \param[in] prefix : Prefix received
 * \param[in] max    : Buffer max
 * \return None
 */
typedef void (*cm_terminal_complete_t)(void* p_arg, char* prefix, uint16_t max);

/** \brief Terminal info */
typedef struct cm_terminal_info {
    void       *p_history;
    void       *p_recv_buf;
    void       *p_send_buf;
    uint16_t    recv_size;
    uint16_t    send_size;
    uint16_t    his_size;
    const char* prompt;

    cm_terminal_line_t     pfn_line_handle;
    cm_terminal_complete_t pfn_complete;
} cm_terminal_info_t;

/** \brief Terminal state */
typedef enum cm_terminal_stat {
    CM_TERMINAL_STATE_WAIT_NORMAL,
    CM_TERMINAL_STATE_WAIT_SPEC_KEY,
    CM_TERMINAL_STATE_WAIT_FUNC_KEY,
} cm_terminal_stat_t;

/** \brief Terminal define */
typedef struct cm_terminal {
    void                     *p_arg;
    uint16_t                  line_size;
    char                     *line;
    uint16_t                  line_position;
    uint16_t                  line_cur_pos;
    uint8_t                   echo_mode;
    const char*               prompt;
    cm_terminal_stat_t        stat;
    uint16_t                  history_used;
    uint16_t                  history_current;
    uint16_t                  history_count;
    cm_msg_queue_t            msg_queue;
    const cm_terminal_info_t *p_info;
} cm_terminal_t;

#if defined(__cplusplus)
extern "C" {
#endif // __cplusplus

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
                      uint8_t                   echo_mode);

/**
 * \brief Load a line into terminal history
 * \param[in] p_terminal : Pointer to the terminal memory
 * \param[in] line       : History line string
 * \return 0 Load OK, -1 Load failed
 */
int cm_terminal_history_load_line(cm_terminal_t *p_terminal, const char *line);


/**
 * \brief Terminal thread entry
 * \param[in] p_ter : Pointer to the terminal memory
 * \return None
 */
void* cm_terminal_thread(void *p_ter);

#if defined(__cplusplus)
}
#endif // __cplusplus

#endif /* __CM_TERMINAL_H_ */
