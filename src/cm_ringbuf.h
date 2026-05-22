/**
 * \file cm_ringbuf.h
 *
 * \brief Ring buffer interface
 *
 * \internal
 * \par Modification history
 * - 1.00 2023-08-01 MeM : first create the file
 * \endinternal
 */

#ifndef __CM_RINGBUF_H_
#define __CM_RINGBUF_H_

#include "stdint.h"

/** \brief Ringbuf define */
typedef struct cm_ringbuf {
    uint32_t front;
    uint32_t rear;
    uint32_t size;
    uint32_t max;
    uint8_t* p_buf;
} cm_ringbuf_t;

/**
 * \brief Initialize the ring buffer
 * \param[in] p_rb  : Pointer to the ring buffer
 * \param[in] p_buf : Ring buffer memory
 * \param[in] size  : Ring buffer memory size
 * \return 0 Initialize OK
 */
int cm_ringbuf_init(cm_ringbuf_t* p_rb, void* p_buf, uint32_t size);

/**
 * \brief Get the ring buffer data size
 * \param[in] p_rb   : Pointer to the ring buffer
 * \return The ring buffer data size
 */
int cm_ringbuf_data_size(cm_ringbuf_t* p_rb);

/**
 * \brief Get the ring buffer space size
 * \param[in] p_rb : Pointer to the ring buffer
 * \return The ring buffer space size
 */
int cm_ringbuf_space_size(cm_ringbuf_t* p_rb);

/**
 * \brief Clear the ring buffer
 * \param[in] p_rb : Pointer to the ring buffer
 * \return 0 Clear OK
 */
int cm_ringbuf_clr(cm_ringbuf_t* p_rb);

/**
 * \brief Push data to ring buffer
 * \param[in] p_rb   : Pointer to the ring buffer
 * \param[in] p_data : Pointer to the data
 * \param[in] length : Data size
 * \return Size into ring buffer
 */
int cm_ringbuf_put(cm_ringbuf_t* p_rb, const void* p_data, uint32_t length);

/**
 * \brief Put char to ring buffer
 * \param[in] p_rb : Pointer to the ring buffer
 * \param[in] data : Char to be put
 * \return Size into ring buffer
 */
int cm_ringbuf_putchar(cm_ringbuf_t* p_rb, uint8_t data);

/**
 * \brief Put char to ring buffer force
 * \param[in] p_rb : Pointer to the ring buffer
 * \param[in] data : Char to be put
 * \return Size into ring buffer
 */
int cm_ringbuf_putchar_force(cm_ringbuf_t* p_rb, uint8_t data);

/**
 * \brief Get data form ring buffer
 * \param[in] p_rb   : Pointer to the ring buffer
 * \param[in] p_buf  : Pointer to the buffer
 * \param[in] length : Buffer size
 * \return Size has be read
 */
int cm_ringbuf_get(cm_ringbuf_t* p_rb, void* p_buf, uint32_t length);

/**
 * \brief Get char from the ring buffer
 * \param[in] p_rb   : Pointer to the ring buffer
 * \param[out] data  : Pointer to the save data
 * \return Size has be read
 */
int cm_ringbuf_getchar(cm_ringbuf_t* p_rb, uint8_t* data);

/**
 * \brief Read data form ring buffer(not clear the data)
 * \param[in] p_rb   : Pointer to the ring buffer
 * \param[in] off    : Read offset
 * \param[in] p_buf  : Pointer to the buffer
 * \param[in] length : Buffer size
 * \return Size has be read
 */
int cm_ringbuf_read(cm_ringbuf_t* p_rb, uint32_t off, void* p_buf, uint32_t length);

/**
 * \brief Remove the head data
 * \param[in] p_rb   : Pointer to the ring buffer
 * \param[in] length : Remove size
 * \return Size has be remove
 */
int cm_ringbuf_head_rm(cm_ringbuf_t* p_rb, uint32_t length);

/**
 * \brief Compare data from ringbuf
 * \param[in] p_rb   : Pointer to the ring buffer
 * \param[in] off    : Data off
 * \param[in] p_data : Pointer to the compare data
 * \param[in] size   : Data size
 * \return 0 Is same 
 */
int cm_ringbuf_compare(cm_ringbuf_t* p_rb, uint32_t off, void* p_data, uint32_t size);

#endif /* __CM_RINGBUF_H_ */
