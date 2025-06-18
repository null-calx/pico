#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
#include "hardware/i2c.h"

#define SSD1306_HEIGHT              64
#define SSD1306_WIDTH               128

#define SSD1306_I2C_ADDR            _u(0x3C)

#define SSD1306_I2C_CLK             1000

#define SSD1306_SET_MEM_MODE        _u(0x20)
#define SSD1306_SET_COL_ADDR        _u(0x21)
#define SSD1306_SET_PAGE_ADDR       _u(0x22)
#define SSD1306_SET_HORIZ_SCROLL    _u(0x26)
#define SSD1306_SET_SCROLL          _u(0x2E)

#define SSD1306_SET_DISP_START_LINE _u(0x40)

#define SSD1306_SET_CONTRAST        _u(0x81)
#define SSD1306_SET_CHARGE_PUMP     _u(0x8D)

#define SSD1306_SET_SEG_REMAP       _u(0xA0)
#define SSD1306_SET_ENTIRE_ON       _u(0xA4)
#define SSD1306_SET_ALL_ON          _u(0xA5)
#define SSD1306_SET_NORM_DISP       _u(0xA6)
#define SSD1306_SET_INV_DISP        _u(0xA7)
#define SSD1306_SET_MUX_RATIO       _u(0xA8)
#define SSD1306_SET_DISP            _u(0xAE)
#define SSD1306_SET_COM_OUT_DIR     _u(0xC0)
#define SSD1306_SET_COM_OUT_DIR_FLIP _u(0xC0)

#define SSD1306_SET_DISP_OFFSET     _u(0xD3)
#define SSD1306_SET_DISP_CLK_DIV    _u(0xD5)
#define SSD1306_SET_PRECHARGE       _u(0xD9)
#define SSD1306_SET_COM_PIN_CFG     _u(0xDA)
#define SSD1306_SET_VCOM_DESEL      _u(0xDB)

#define SSD1306_PAGE_HEIGHT         _u(8)
#define SSD1306_NUM_PAGES           (SSD1306_HEIGHT / SSD1306_PAGE_HEIGHT)
#define SSD1306_BUF_LEN             (SSD1306_NUM_PAGES * SSD1306_WIDTH)

#define SSD1306_WRITE_MODE         _u(0xFE)
#define SSD1306_READ_MODE          _u(0xFF)

#define array_length(x)            (sizeof (x) / (sizeof (x[0])))

void send_cmd(uint8_t cmd) {
    uint8_t buf[2] = { 0x80, cmd };
    i2c_write_blocking(i2c_default, SSD1306_I2C_ADDR, buf, 2, false);
}

void send_cmd_list(uint8_t *cmd_list, size_t len) {
    for (size_t i = 0; i < len; ++ i)
	send_cmd(cmd_list[i]);
}

void display_init() {
    uint8_t cmd_list[] = {
        SSD1306_SET_DISP,               // set display off
        /* memory mapping */
        SSD1306_SET_MEM_MODE,           // set memory address mode 0 = horizontal, 1 = vertical, 2 = page
        0x00,                           // horizontal addressing mode
        /* resolution and layout */
        SSD1306_SET_DISP_START_LINE,    // set display start line to 0
        SSD1306_SET_SEG_REMAP | 0x01,   // set segment re-map, column address 127 is mapped to SEG0
        SSD1306_SET_MUX_RATIO,          // set multiplex ratio
        SSD1306_HEIGHT - 1,             // Display height - 1
        SSD1306_SET_COM_OUT_DIR | 0x08, // set COM (common) output scan direction. Scan from bottom up, COM[N-1] to COM0
        SSD1306_SET_DISP_OFFSET,        // set display offset
        0x00,                           // no offset
        SSD1306_SET_COM_PIN_CFG,        // set COM (common) pins hardware configuration. Board specific magic number.
                                        // 0x02 Works for 128x32, 0x12 Possibly works for 128x64. Other options 0x22, 0x32
#if ((SSD1306_WIDTH == 128) && (SSD1306_HEIGHT == 32))
        0x02,
#elif ((SSD1306_WIDTH == 128) && (SSD1306_HEIGHT == 64))
        0x12,
#else
        0x02,
#endif
        /* timing and driving scheme */
        SSD1306_SET_DISP_CLK_DIV,       // set display clock divide ratio
        0x80,                           // div ratio of 1, standard freq
        SSD1306_SET_PRECHARGE,          // set pre-charge period
        0xF1,                           // Vcc internally generated on our board
        SSD1306_SET_VCOM_DESEL,         // set VCOMH deselect level
        0x30,                           // 0.83xVcc
        /* display */
        SSD1306_SET_CONTRAST,           // set contrast control
        0xFF,
        SSD1306_SET_ENTIRE_ON,          // set entire display on to follow RAM content
        SSD1306_SET_NORM_DISP,          // set normal (not inverted) display
        SSD1306_SET_CHARGE_PUMP,        // set charge pump
        0x14,                           // Vcc internally generated on our board
        SSD1306_SET_SCROLL | 0x00,      // deactivate horizontal scrolling if set. This is necessary as memory writes will corrupt if scrolling was enabled
        SSD1306_SET_DISP | 0x01,	// turn display on
    };

    send_cmd_list(cmd_list, array_length(cmd_list));
}

void render_buf(uint8_t *buf, size_t buf_length) {
    uint8_t cmd_list[] = {
	SSD1306_SET_COL_ADDR,
	0, SSD1306_WIDTH - 1,
	SSD1306_SET_PAGE_ADDR,
	0, SSD1306_NUM_PAGES - 1,
    };

    send_cmd_list(cmd_list, array_length(cmd_list));
    i2c_write_blocking(i2c_default, SSD1306_I2C_ADDR, buf, buf_length, false);
}

bool get_pixel(uint8_t *data, size_t x, size_t y) {
    size_t idx = (y / 8) * SSD1306_WIDTH + x;
    uint8_t byte = data[idx];
    return byte & (1 << (y % 8));
}

void set_pixel(uint8_t *data, size_t x, size_t y, bool on) {
    size_t idx = (y / 8) * SSD1306_WIDTH + x;
    uint8_t byte = data[idx];

    if (on)
	byte |= 1 << (y % 8);
    else
	byte &= ~(1 << (y % 8));

    data[idx] = byte;
}

int count_neighbours(uint8_t *data, size_t x, size_t y) {
    int count = 0;
    for (int i = -1; i < 2; ++ i)
	for (int j = -1; j < 2; ++ j) {
	    if (i == 0 && j == 0)
		continue;
	    if (get_pixel(data, (SSD1306_WIDTH + x + i) % SSD1306_WIDTH, (SSD1306_HEIGHT + y + j) % SSD1306_HEIGHT))
		++ count;
	}
    return count;
}

void game_of_life(uint8_t *data_from, uint8_t *data_to) {
    for (size_t i = 0; i < SSD1306_WIDTH; ++ i)
	for (size_t j = 0; j < SSD1306_HEIGHT; ++ j) {
	    int neighbours = count_neighbours(data_from, i, j);
	    if (neighbours == 2) {
		set_pixel(data_to, i, j, get_pixel(data_from, i, j));
	    } else if (neighbours == 3) {
		set_pixel(data_to, i, j, true);
	    } else {
		set_pixel(data_to, i, j, false);
	    }
	}
}

int main() {
    size_t i;
    uint8_t buf_a[SSD1306_BUF_LEN + 1], buf_b[SSD1306_BUF_LEN + 1];

    buf_a[0] = 0x40;
    memset(buf_a + 1, 0, SSD1306_BUF_LEN);
    buf_b[0] = 0x40;
    memset(buf_b + 1, 0, SSD1306_BUF_LEN);

    uint8_t *data_a = buf_a + 1;
    uint8_t *data_b = buf_b + 1;

    stdio_init_all();
    gpio_init(PICO_DEFAULT_LED_PIN);
    gpio_set_dir(PICO_DEFAULT_LED_PIN, GPIO_OUT);
    i2c_init(i2c_default, SSD1306_I2C_CLK * 1000);
    gpio_set_function(PICO_DEFAULT_I2C_SDA_PIN, GPIO_FUNC_I2C);
    gpio_set_function(PICO_DEFAULT_I2C_SCL_PIN, GPIO_FUNC_I2C);
    gpio_pull_up(PICO_DEFAULT_I2C_SDA_PIN);
    gpio_pull_up(PICO_DEFAULT_I2C_SCL_PIN);

    display_init();

    send_cmd(SSD1306_SET_ALL_ON);
    sleep_ms(500);
    render_buf(buf_a, SSD1306_BUF_LEN + 1);
    send_cmd(SSD1306_SET_ENTIRE_ON);
    sleep_ms(500);

    /* for (size_t j = 0; j < 50; ++ j) */
    /* 	for (size_t k = 0; k < 50; ++ k) */
    /* 	    set_pixel(data_a, j, k, true); */

    /* set_pixel(data_a, 11, 11, true); */
    /* set_pixel(data_a, 13, 11, true); */
    /* set_pixel(data_a, 12, 12, true); */
    /* set_pixel(data_a, 13, 12, true); */
    /* set_pixel(data_a, 12, 13, true); */

    uint8_t state = 13;

    for (size_t j = 0; j < SSD1306_BUF_LEN; ++ j) {
	data_a[j] = state;
	state ^= state << 1;
	state ^= state >> 1;
	state ^= state << 2;
    }

    while (true) {
	printf(".");
	gpio_put(PICO_DEFAULT_LED_PIN, i & 1);
	game_of_life(i & 1 ? data_a : data_b, i & 1 ? data_b : data_a);
	render_buf(i & 1 ? buf_a : buf_b, SSD1306_BUF_LEN + 1);
	sleep_ms(25);
	if (i++ % 40 == 0) {
	    printf("\n");
	}
    }
}
