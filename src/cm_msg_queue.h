/**
 * \file cm_msg_queue.h
 *
 * \brief Msg queue interface
 *
 * \internal
 * \par Modification history
 * - 1.00 2023-08-01 MeM : first create the file
 * \endinternal
 */

#ifndef __CM_MSG_QUEUE_H_
#define __CM_MSG_QUEUE_H_

#include "cm_ringbuf.h"

/** \brief Msg queue define */
typedef struct cm_msg_queue {
    cm_ringbuf_t ring;
    uint32_t     count;
    uint16_t     attr_size;
} cm_msg_queue_t;

/**
 * \brief Initialize the ring buffer
 * \param[in] p_queue   : Pointer to the ring buffer
 * \param[in] p_buf     : Ring buffer memory
 * \param[in] size      : Buffer memory size
 * \param[in] attr_size : Attribute size
 * \return 0 Initialize OK
 */
int cm_msg_queue_init(cm_msg_queue_t* p_queue, void* p_buf, uint32_t size, uint16_t attr_size);

/**
 * \brief Get the message space size can be used
 * \param[in] p_queue : Pointer to the message queue memory
 * \return Space size can be used
 */
uint32_t cm_msg_queue_space(cm_msg_queue_t* p_queue);

/**
 * \brief Is message queue is empty
 * \param[in] p_queue : Pointer to the message queue memory
 * \return 1 :Empty, 0 : Not empty
 */
uint8_t cm_msg_queue_empty(cm_msg_queue_t* p_queue);

/**
 * \brief Get the message count in message queue
 * \param[in] p_queue : Pointer to the message queue memory
 * \return Message queue count
 */
uint32_t cm_msg_queue_count(cm_msg_queue_t* p_queue);

/**
 * \brief Clear message
 * \param[in] p_queue :Pointer to the message queue memory
 * \return 0 Clear OK
 */
int cm_msg_queue_clr(cm_msg_queue_t* p_queue);

/**
 * \brief Push a message into queue
 * \param[in] p_queue : Pointer to the message queue memory
 * \param[in] p_attr  : Pointer to the attribute data
 * \param[in] p_data  : Pointer to the message data
 * \param[in] size    : Data size
 * \return 0 Push OK
 */
int cm_msg_queue_push(cm_msg_queue_t* p_queue,
                      void*           p_attr,
                      const void*     p_data,
                      uint16_t        size);

/**
 * \brief Push a message into queue force
 * \param[in] p_queue : Pointer to the message queue memory
 * \param[in] p_attr  : Pointer to the attribute data
 * \param[in] p_data  : Pointer to the message data
 * \param[in] size    : Data size
 * \return 0 Push OK
 */
int cm_msg_queue_push_force(cm_msg_queue_t* p_queue,
                            void*           p_attr,
                            const void*     p_data,
                            uint16_t        size);

/**
 * \brief Pop a message from queue
 * \param[in] p_queue : Pointer to the message queue memory
 * \param[in] p_attr  : Pointer to the attribute buffer(NULL not save)
 * \param[in] p_buf   : Pointer to the buffer save message
 * \param[in] size    : Buffer size
 * \return Message size in buffer
 */
int cm_msg_queue_pop(cm_msg_queue_t* p_queue, void* p_attr, void* p_buf, uint16_t size);

/**
 * \brief Get the special number message data
 * \param[in] p_queue : Pointer to the message queue memory
 * \param[in] pos     : The special message number
 * \param[in] p_buf   : Pointer to the buffer save message
 * \param[in] size    : Buffer size
 * \return Message size in buffer
 */
int cm_msg_queue_pos_data(cm_msg_queue_t* p_queue, uint16_t pos, void* p_buf, uint16_t size);

/**
 * \brief Get the special number message attribute
 * \param[in] p_queue : Pointer to the message queue memory
 * \param[in] pos     : The special message number
 * \param[in] p_buf   : Pointer to the buffer save attribute
 * \param[in] size    :Buffer size
 * \return attribute size in buffer
 */
int cm_msg_queue_pos_attr(cm_msg_queue_t* p_queue, uint16_t pos, void* p_buf, uint16_t size);

/**
 * \brief Get the special number message data size
 * \param[in] p_queue :Pointer to the message queue memory
 * \return The special number message data size
 */
int cm_msg_queue_pos_data_size(cm_msg_queue_t *p_queue, uint16_t pos);

/**
 * \brief Compare data is same with queue 
 * \param[in] p_queue : Pointer to the message queue memory
 * \param[in] p_data  : Pointer to the buffer save data
 * \param[in] size    : Data size
 * \return 0 Is same as queue data
 */
int cm_msg_queue_pos_data_cmp(cm_msg_queue_t *p_queue, uint16_t pos, void* p_data, uint16_t size);

#endif /* __CM_MSG_QUEUE_H_ */
