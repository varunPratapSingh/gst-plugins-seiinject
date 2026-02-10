#include "gsth264seiinject.h"
#include <gst/gst.h>
#include <gst/base/gstbasetransform.h>
#include <string.h>

GST_DEBUG_CATEGORY_STATIC (gst_h264_sei_inject_debug);
#define GST_CAT_DEFAULT gst_h264_sei_inject_debug

struct _GstH264SeiInject {
  GstBaseTransform parent;
  gchar *payload;
};

G_DEFINE_TYPE(GstH264SeiInject, gst_h264_sei_inject, GST_TYPE_BASE_TRANSFORM);

static gboolean gst_h264_sei_inject_start(GstBaseTransform *base) {
  GstH264SeiInject *self = GST_H264_SEI_INJECT(base);
  if (!self->payload)
    self->payload = g_strdup("Default SEI");
  return TRUE;
}
/*
static gboolean gst_h264_sei_inject_transform_ip(GstBaseTransform *base, GstBuffer *buf) {
  GstH264SeiInject *self = GST_H264_SEI_INJECT(base);
  GstMapInfo map;
  if (gst_buffer_map(buf, &map, GST_MAP_WRITE)) {
    GST_DEBUG_OBJECT(self, "Injecting SEI payload: %s", self->payload);
    gst_buffer_unmap(buf, &map);
  }
  return TRUE;
}
*/


static GstFlowReturn
gst_h264_sei_inject_transform_ip (GstBaseTransform *base, GstBuffer *buf)
{
    GstH264SeiInject *self = GST_H264_SEI_INJECT (base);

    if (self->payload && strlen(self->payload) > 0) {
        GST_INFO_OBJECT (self, "Injecting SEI payload: %s", self->payload);

        const gchar *payload = self->payload;
        guint payload_len = strlen(payload);

        // Build a new SEI NAL buffer
        GstBuffer *sei_buf = gst_buffer_new_and_alloc(5 + payload_len + 1);
        GstMapInfo map;
        gst_buffer_map(sei_buf, &map, GST_MAP_WRITE);

        // H.264 NAL start code
        map.data[0] = 0x00;
        map.data[1] = 0x00;
        map.data[2] = 0x00;
        map.data[3] = 0x01;
        map.data[4] = 0x06; // SEI NAL unit type

        memcpy(&map.data[5], payload, payload_len);
        map.data[5 + payload_len] = 0x80; // rbsp_trailing_bits

        gst_buffer_unmap(sei_buf, &map);

        // Prepend SEI before the original frame
        GstBuffer *out = gst_buffer_append(sei_buf, gst_buffer_ref(buf));

        // Replace input buffer with new buffer
        gst_buffer_copy_into(buf, out, GST_BUFFER_COPY_ALL, 0, -1);
        gst_buffer_unref(out);
    }

    return GST_FLOW_OK;
}


/*
static GstFlowReturn
gst_h264_sei_inject_transform_ip (GstBaseTransform *base, GstBuffer *buf)
{
    GstH264SeiInject *self = GST_H264_SEI_INJECT (base);

    if (self->payload && strlen(self->payload) > 0) {
        GST_INFO_OBJECT (self, "Injecting SEI payload: %s", self->payload);

        const gchar *payload = self->payload;
        guint payload_len = strlen(payload);

        // Build SEI NAL
        GstBuffer *sei_buf = gst_buffer_new_and_alloc(5 + payload_len + 1);
        GstMapInfo map;
        gst_buffer_map(sei_buf, &map, GST_MAP_WRITE);

        // Start code
        map.data[0] = 0x00;
        map.data[1] = 0x00;
        map.data[2] = 0x00;
        map.data[3] = 0x01;
        map.data[4] = 0x06;  // NAL unit type = SEI

        // Payload (simple: just raw string)
        memcpy(&map.data[5], payload, payload_len);
        map.data[5 + payload_len] = 0x80; // rbsp_trailing_bits

        gst_buffer_unmap(sei_buf, &map);

        // Prepend SEI buffer before original
        GstBuffer *out = gst_buffer_append(sei_buf, gst_buffer_ref(buf));

        gst_buffer_copy_into(buf, out, GST_BUFFER_COPY_ALL, 0, -1);
        gst_buffer_unref(out);
    }

    return GST_FLOW_OK;
}
*/
static void gst_h264_sei_inject_set_property(GObject *object, guint prop_id, const GValue *value, GParamSpec *pspec) {
  GstH264SeiInject *self = GST_H264_SEI_INJECT(object);
  switch (prop_id) {
    case 1:
      g_free(self->payload);
      self->payload = g_value_dup_string(value);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
  }
}

static void gst_h264_sei_inject_get_property(GObject *object, guint prop_id, GValue *value, GParamSpec *pspec) {
  GstH264SeiInject *self = GST_H264_SEI_INJECT(object);
  switch (prop_id) {
    case 1:
      g_value_set_string(value, self->payload);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
  }
}

static void gst_h264_sei_inject_dispose(GObject *object) {
  GstH264SeiInject *self = GST_H264_SEI_INJECT(object);
  g_clear_pointer(&self->payload, g_free);
  G_OBJECT_CLASS(gst_h264_sei_inject_parent_class)->dispose(object);
}


static void gst_h264_sei_inject_class_init(GstH264SeiInjectClass *klass) {
  GObjectClass *gobject_class = G_OBJECT_CLASS(klass);
  GstElementClass *element_class = GST_ELEMENT_CLASS(klass);
  GstBaseTransformClass *base_class = GST_BASE_TRANSFORM_CLASS(klass);

  gobject_class->set_property = gst_h264_sei_inject_set_property;
  gobject_class->get_property = gst_h264_sei_inject_get_property;
  gobject_class->dispose = gst_h264_sei_inject_dispose;

  g_object_class_install_property(gobject_class, 1,
    g_param_spec_string("payload", "Payload", "SEI Payload", NULL, G_PARAM_READWRITE));

  base_class->start = gst_h264_sei_inject_start;
  base_class->transform_ip = gst_h264_sei_inject_transform_ip;

  // ✅ Add pad templates for sink and src 
  GstCaps *caps = gst_caps_from_string("video/x-h264, stream-format=(string)byte-stream, alignment=(string)au");

  gst_element_class_add_pad_template(element_class,
    gst_pad_template_new("sink", GST_PAD_SINK, GST_PAD_ALWAYS, caps));

  gst_element_class_add_pad_template(element_class,
    gst_pad_template_new("src", GST_PAD_SRC, GST_PAD_ALWAYS, caps));

  gst_caps_unref(caps);

  //Set element metadata 
  gst_element_class_set_static_metadata(element_class,
    "H264 SEI Injector", "Filter/Video/Codec",
    "Injects SEI NAL units into H.264 bitstream",
    "Varun Pratap Singh <varun@example.com>");
}

static void gst_h264_sei_inject_init(GstH264SeiInject *self) {
  self->payload = NULL;
}

static gboolean
plugin_init (GstPlugin * plugin)
{
  GST_DEBUG_CATEGORY_INIT (gst_h264_sei_inject_debug,
                           "h264seiinject", 0,
                           "H264 SEI Inject Debug");

  return gst_element_register (plugin,
                               "h264seiinject",   /* element name in pipelines */
                               GST_RANK_NONE,
                               GST_TYPE_H264_SEI_INJECT);
}

/* Package, version, license, origin */
GST_PLUGIN_DEFINE (
    GST_VERSION_MAJOR,
    GST_VERSION_MINOR,
    h264seiinject,               /* plugin name */
    "H.264 SEI Injector Plugin", /* description */
    plugin_init,                 /* init function */
    "2.2",                       /* version */
    "LGPL",                      /* license */
    "GStreamer",                 /* package */
    "https://gstreamer.freedesktop.org/" /* origin */
)
