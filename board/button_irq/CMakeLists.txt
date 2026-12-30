cmake_minimum_required(VERSION 3.16)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
# 本机内存紧张，32 路并发 + ccache 会挤爆内存导致编译卡死；在工程内固定关闭 ccache
set(CCACHE_ENABLE OFF)
project(button_irq)

