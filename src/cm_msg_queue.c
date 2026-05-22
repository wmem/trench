/**
 * \file cm_msg_queue.c
 *
 * \brief Msg queue interface
 *
 * \internal
 * \par Modification history
 * - 1.00 2023-08-01 MeM : first create the file
 * \endinternal
 */
#include "cm_msg_queue.h"
#include "cm_ringbuf.h"

int cm_msg_queue_init(cm_msg_queue_t* p_queue, void* p_buf, uint32_t size, uint16_t attr_size)
{
    cm_ringbuf_init(&p_queue->ring, p_buf, size);
    p_queue->count = 0;
    p_queue->attr_size = attr_size;
    return 0;
}

uint32_t cm_msg_queue_space(cm_msg_queue_t *p_queue)
{
    if (cm_ringbuf_space_size(&p_queue->ring) <= 2 + p_queue->attr_size) {
        return 0;
    }

    return cm_ringbuf_space_size(&p_queue->ring) - (2 + p_queue->attr_size);
}

uint8_t cm_msg_queue_empty(cm_msg_queue_t *p_queue)
{
    return p_queue->count == 0;
}

uint32_t cm_msg_queue_count(cm_msg_queue_t *p_queue)
{
    return p_queue->count;
}

int cm_msg_queue_clr(cm_msg_queue_t *p_queue)
{
    cm_ringbuf_clr(&p_queue->ring);
    p_queue->count = 0;
    return 0;
}

//Push a msg(buf0+buf1) to ringbug
static int __queue_push_multi(cm_msg_queue_t *p_queue,
                              const void     *p_data1,
                              uint16_t        size1,
                              const void     *p_data2,
                              uint16_t        size2)
{


    uint16_t size = size1 + size2;

    if (cm_ringbuf_space_size(&p_queue->ring) < size + 2) {
        return -1;
    }

    cm_ringbuf_put(&p_queue->ring, &size, 2);
    cm_ringbuf_put(&p_queue->ring, p_data1, size1);
    cm_ringbuf_put(&p_queue->ring, p_data2, size2);
    p_queue->count++;
    return 0;
}

#ifndef BUG_ON
#define BUG_ON() while(1)
#endif

//Get the msg first char index at ringbuf
static int __queue_buf_off(cm_msg_queue_t *p_queue, uint16_t pos)
{
    int ret = -1;
    uint16_t len;
    uint16_t pos_ring = 0;
    uint16_t cur = 0;
    uint16_t size_ring = cm_ringbuf_data_size(&p_queue->ring);

    do {

        ret = cm_ringbuf_read(&p_queue->ring, pos_ring, &len, 2);
        if (ret != 2) {
            ret = -2;
            break;
        }

        if (cm_ringbuf_data_size(&p_queue->ring) < pos_ring + len + 2) {
            BUG_ON();
            cm_msg_queue_clr(p_queue);
            ret = -3;
            break;
        }

        if (cur != pos) {
            cur++;
            pos_ring += 2 + len;
            ret = -1;
            continue;
        }

        ret = pos_ring;
        break;

    } while(pos_ring < size_ring);

    return ret;
}

//Get the msg data from ringbuf
static int __queue_pos_off_data(cm_msg_queue_t *p_queue, uint32_t pos, uint16_t off, void *p_buf, uint16_t size)
{
    int ret;
    uint16_t len;
    int pos_ring = 0;

    do {

        pos_ring = __queue_buf_off(p_queue, pos);
        if (pos_ring < 0) {
            ret = -1;
            break;
        }

        //get length
        ret = cm_ringbuf_read(&p_queue->ring, pos_ring, &len, 2);
        if (ret != 2) {
            ret = -1;
            break;
        }

        //remain data is not enough
        if (cm_ringbuf_data_size(&p_queue->ring) < pos_ring + len + 2) {
            BUG_ON();
            cm_msg_queue_clr(p_queue);
            ret = -2;
            break;
        }

        if (len <= off) {
            ret = -3;
            break;
        }

        len -= off;
        if (size > len) {
            size = len;
        }

        cm_ringbuf_read(&p_queue->ring, pos_ring+2+off, p_buf, size);
        ret = size;
    } while(0);

    return ret;
}

//Pop msg from ringbuf
// Off : data read off
static int __queue_pop_off(cm_msg_queue_t *p_queue, uint16_t off, void *p_buf, uint16_t size)
{
    int ret;
    uint16_t len;
    do {

        ret = cm_ringbuf_get(&p_queue->ring, &len, 2);
        if (ret != 2) {
            ret = -1;
            break;
        }

        if (cm_ringbuf_data_size(&p_queue->ring) < len) {
            BUG_ON();
            cm_msg_queue_clr(p_queue);
            ret = -2;
            break;
        }

        if (off >= len) {
            cm_ringbuf_head_rm(&p_queue->ring, len);
            ret = -3;
            p_queue->count--;
            break;
        }

        if (off > 0) {
            cm_ringbuf_head_rm(&p_queue->ring, off);
        }

        len -= off;

        if (size < len) {
            cm_ringbuf_get(&p_queue->ring, p_buf, size);
            cm_ringbuf_head_rm(&p_queue->ring, len - size);
            ret = size;
        } else {
            cm_ringbuf_get(&p_queue->ring, p_buf, len);
            ret = len;
        }

        p_queue->count--;
    } while(0);

    return ret;
}



int cm_msg_queue_push(cm_msg_queue_t* p_queue,
                      void*           p_attr,
                      const void*     p_data,
                      uint16_t        size)
{
    return __queue_push_multi(p_queue, p_attr, p_queue->attr_size, p_data, size);
}

int cm_msg_queue_push_force(cm_msg_queue_t* p_queue, void* p_attr, const void* p_data, uint16_t size)
{
    uint16_t all_len = p_queue->attr_size + size + 2;
    while(cm_ringbuf_space_size(&p_queue->ring) < all_len && p_queue->count) {
        uint8_t temp;
        __queue_pop_off(p_queue, 0, &temp, 1);
    }
    return __queue_push_multi(p_queue, p_attr, p_queue->attr_size, p_data, size);
}

int cm_msg_queue_pop(cm_msg_queue_t *p_queue, void *p_attr, void *p_buf, uint16_t size)
{
    if (p_queue->count == 0) {
        return 0;
    }

    if (p_attr) {
        __queue_pos_off_data(p_queue, 0, 0, p_attr, p_queue->attr_size);
    }

    return __queue_pop_off(p_queue, p_queue->attr_size, p_buf, size);
}

int cm_msg_queue_pos_data(cm_msg_queue_t *p_queue, uint16_t pos, void *p_buf, uint16_t size)
{
    if (!p_buf || size == 0) {
        return 0;
    }

    return __queue_pos_off_data(p_queue, pos, p_queue->attr_size, p_buf, size);
}

int cm_msg_queue_pos_attr(cm_msg_queue_t *p_queue, uint16_t pos, void *p_buf, uint16_t size)
{
    if (!p_buf || size == 0) {
        return 0;
    }

    return __queue_pos_off_data(p_queue, pos, 0, p_buf, size);
}

int cm_msg_queue_pos_data_size(cm_msg_queue_t *p_queue, uint16_t pos)
{
    int ret;
    uint16_t len;
    int pos_ring = 0;

    do {
        if (pos >= p_queue->count) {
            ret = -1;
            break;
        }

        pos_ring = __queue_buf_off(p_queue, pos);
        if (pos_ring < 0) {
            ret = -2;
            break;
        }

        ret = cm_ringbuf_read(&p_queue->ring, pos_ring, &len, 2);
        if (ret != 2) {
            ret = -3;
            break;
        }

        ret = len - p_queue->attr_size;
    } while(0);

    return ret;
}

int cm_msg_queue_pos_data_cmp(cm_msg_queue_t *p_queue, uint16_t pos, void* p_data, uint16_t size)
{
    int ret;
    uint16_t len;
    int pos_ring = 0;

    do {
        if (pos >= p_queue->count) {
            ret = -1;
            break;
        }

        pos_ring = __queue_buf_off(p_queue, pos);
        if (pos_ring < 0) {
            ret = -1;
            break;
        }

        ret = cm_ringbuf_read(&p_queue->ring, pos_ring, &len, 2);
        if (ret != 2) {
            ret = -1;
            break;
        }

        if (len != p_queue->attr_size + size) {
            ret = -1;
            break;
        }

        ret = cm_ringbuf_compare(&p_queue->ring, pos_ring + 2 + p_queue->attr_size, p_data, size);
    } while(0);

    return ret;
}

//end file
