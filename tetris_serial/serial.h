#pragma once

void serial_func_init(const wchar_t* port);
void serial_write(const char* data, int data_len);
void serial_func_close();