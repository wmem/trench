/**
 * \file cm_ringbuf.c
 *
 * \brief Ring buffer interface
 *
 * \internal
 * \par Modification history
 * - 1.00 2017-08-18 MeM : first create the file
 * \endinternal
 */

#include "string.h"
#include "cm_def.h"
#include "cm_ringbuf.h"

int cm_ringbuf_init(cm_ringbuf_t* p_rb, void* p_buf, uint32_t size)
{
    p_rb->front = 0;
    p_rb->rear  = 0;
    p_rb->size  = 0;
    p_rb->max   = size;
    p_rb->p_buf = p_buf;
    return 0;
}

int cm_ringbuf_clr(cm_ringbuf_t* p_rb)
{
    p_rb->front = 0;
    p_rb->rear  = 0;
    p_rb->size  = 0;
    return 0;
}

int cm_ringbuf_data_size(cm_ringbuf_t* p_rb)
{
    return p_rb->size;
}

int cm_ringbuf_space_size(cm_ringbuf_t* p_rb)
{
    return p_rb->max - p_rb->size;
}

int cm_ringbuf_put(cm_ringbuf_t* p_rb, const void* p_data1, uint32_t length)
{
    const uint8_t* p_data = p_data1;
    uint32_t size = p_rb->max - p_rb->size;

    if (size == 0 || length == 0) {
        return 0;
    }

    if (size < length) {
        length = size;
    }

    if (p_rb->rear + length <= p_rb->max) {
        memcpy(&p_rb->p_buf[p_rb->rear], p_data, length);
    } else {
        size = p_rb->max - p_rb->rear;
        memcpy(&p_rb->p_buf[p_rb->rear], p_data, size);
        memcpy(&p_rb->p_buf[0], &p_data[size], length - size);
    }

    p_rb->rear  = (p_rb->rear+length) % p_rb->max;
    p_rb->size += length;

    return length;
}

int cm_ringbuf_putchar(cm_ringbuf_t* p_rb, uint8_t data)
{
    if (p_rb->size >= p_rb->max) {
        return 0;
    }

    p_rb->p_buf[p_rb->rear] = data;
    p_rb->rear  = (p_rb->rear+1) % p_rb->max;
    p_rb->size += 1;

    return 1;
}

int cm_ringbuf_putchar_force(cm_ringbuf_t* p_rb, uint8_t data)
{
    if (cm_ringbuf_putchar(p_rb, data) == 1) {
        return 1;
    }

    p_rb->front = (p_rb->front + 1) % p_rb->max;
    p_rb->p_buf[p_rb->rear] = data;
    p_rb->rear = (p_rb->rear + 1) % p_rb->max;

    return 1;
}

int cm_ringbuf_get(cm_ringbuf_t* p_rb, void* p_buf1, uint32_t length)
{
    uint8_t* p_buf = p_buf1;
    if (p_rb->size < length) {
        length = p_rb->size;
    }

    if (length == 0) {
        return 0;
    }

    if (p_rb->front + length <= p_rb->max) {
        memcpy(p_buf, &p_rb->p_buf[p_rb->front], length);
    } else {
        uint32_t size = p_rb->max - p_rb->front;
        memcpy(p_buf, &p_rb->p_buf[p_rb->front],  size);
        memcpy(&p_buf[size], p_rb->p_buf, length - size);
    }

    p_rb->front = (p_rb->front + length) % p_rb->max;
    p_rb->size -= length;

    return length;
}

int cm_ringbuf_getchar(cm_ringbuf_t* p_rb, uint8_t* data)
{
    if (p_rb->size == 0) {
        return 0;
    }

    data[0] = p_rb->p_buf[p_rb->front];
    p_rb->front = (p_rb->front + 1) % p_rb->max;
    p_rb->size -= 1;

    return 1;
}

int cm_ringbuf_read(cm_ringbuf_t* p_rb, uint32_t off, void* p_buf, uint32_t length)
{

    uint8_t *p_data = (uint8_t*)p_buf;
    uint32_t read_index = p_rb->front;
    uint32_t size = p_rb->size;

    if (size <= off || length == 0) {
        return 0;
    }

    size -= off;
    read_index = (p_rb->front + off) % p_rb->max;
    if (size < length) {
        length = size;
    }

    if (read_index + length <= p_rb->max) {
        memcpy(p_data, &p_rb->p_buf[read_index], length);
    } else {
        size = p_rb->max - read_index;
        memcpy(&p_data[0],  &p_rb->p_buf[read_index], size);
        memcpy(&p_data[size], &p_rb->p_buf[0], length - size);
    }
    return length;
}

int cm_ringbuf_head_rm(cm_ringbuf_t* p_rb, uint32_t length)
{
    if (p_rb->size < length) {
        length = p_rb->size;
    }

    if (length == 0) {
        return 0;
    }
    p_rb->front = (p_rb->front + length) % p_rb->max;
    p_rb->size -= length;

    return length;
}

int cm_ringbuf_compare(cm_ringbuf_t* p_rb, uint32_t off, void* p_buf, uint32_t size)
{
    uint8_t* p_data = (uint8_t*)p_buf;
    if (off + size > p_rb->size) {
        return -1;
    }

    uint32_t start = (p_rb->front+off)%p_rb->max;
    if (start + size < p_rb->max) {
        if (memcmp(&p_rb->p_buf[start], p_data, size) != 0) {
            return -1;
        }
        return 0;
    } else {
        uint32_t size1 = p_rb->max - start;
        if (memcmp(&p_rb->p_buf[start], p_data, size1) != 0) {
            return -1;
        }
        uint32_t size2 = size - size1;
        if (memcmp(&p_rb->p_buf[0], &p_data[size1], size2) != 0) {
            return -1;
        }
        return 0;   
    }
 
    return 0;
}

/* end file */
