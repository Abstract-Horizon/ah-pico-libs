# Abstract Horizon Pi Pico Libraries

This is a set of libraries for Pi Pico 2 (Pico 2350).

They include following:


## libreset

This is tiny utility library which allows Pi Pico's bootsel button to be used for exactly that - reset back to USB boot.
When `check_bootsel_reset()` method is called in the main loop, pressing bootsel will convenienty reset Pi Pico.
Very useful for development.

## libhdmi

This is library for creating HDMI output for pi pico.
Current implementation uses Pi Pico's dedicated hardware HSTX with GPIOs that corresponds with Adafruit's HDMI Sock (https://www.adafruit.com/product/5957).

Library is based on https://github.com/fliperama86/pico_hdmi
That includes sound over HDMI as well.


This is made for 7" Waveshare display from Pi Hut: https://thepihut.com/products/7-dvi-display-module-for-raspberry-pi-pico?variant=43349032730819

Original code is from https://www.waveshare.com/wiki/PICO-DVI-LCD

## libblit

This library is to provide some rudimentary blitting methods: copying rectangular area from one format simple bitmap to another format bitmap.
It has several methods:

- `fb_blit()` this method copies region from one to another bitmap (bitmaps formats - width, height, etc can vary).
- `fb_blit_colour()` this method copies on bitmap to screen with several bitmaps using 'colour' to define which destination
  bitmaps will receive '1's and which '0's (that corresponds to 'colour' parameter). 
- `fb_blit_transparent()` - same as `fb_blit_colour()` but this method does not amend 
  destination pixels where source pixel is '0'.
- `fb_draw_rectangle()` - colours a rectangle in memory (setting '1's and '0's per bitmap as per 'colour' parameter)

It is expected that all bitmaps are multiples of 32 - long words aligned.

This is work in progress.

## libtracker

This library is for playing Amiga .mod files using libhdmi library.
It is based on pymod - python code from https://github.com/Prezzodaman/pymod

## libconsole

This is work in progress. This library should bring simple text console in conjuction with libhdmi.

