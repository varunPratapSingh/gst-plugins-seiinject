#pragma once
#include <gst/base/gstbasetransform.h>

#ifndef PACKAGE
#define PACKAGE "gst-plugins-hello"
#endif

G_BEGIN_DECLS

#define GST_TYPE_H264_SEI_INJECT (gst_h264_sei_inject_get_type())
G_DECLARE_FINAL_TYPE(GstH264SeiInject, gst_h264_sei_inject,
                     GST, H264_SEI_INJECT, GstBaseTransform)

G_END_DECLS

