/***************************************************************************
Copyright (c) 2013-2014, Amir Geva
All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:

* Redistributions of source code must retain the above copyright notice, this
  list of conditions and the following disclaimer.

* Redistributions in binary form must reproduce the above copyright notice,
  this list of conditions and the following disclaimer in the documentation
  and/or other materials provided with the distribution.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
***************************************************************************/
#include <cmath>
#include <ogui/rgba_image.h>
#include "png.h"
#include <xstring.h>
#include <ogui/constants.h>
#include <ogui/manager.h>

namespace OGUI {

typedef unsigned char byte;

void read_from_input_stream(png_structp png_ptr, unsigned char* buffer, png_size_t len)
{
  void* ioptr=png_get_io_ptr(png_ptr);
  if (ioptr)
  {
    std::istream* is=reinterpret_cast<std::istream*>(ioptr);
    is->read((char*)buffer,len);
  }
}

struct struct_cleaner
{
  png_structp m_read_png_ptr,m_write_png_ptr;
  png_infop   m_info_ptr;
  FILE*       m_fp;
  struct_cleaner(png_structp read_png_ptr, png_structp write_png_ptr) 
  : m_read_png_ptr(read_png_ptr)
  , m_write_png_ptr(write_png_ptr)
  , m_info_ptr(0)
  , m_fp(0) 
  {}
  ~struct_cleaner()
  {
    if (m_read_png_ptr) png_destroy_read_struct(&m_read_png_ptr,&m_info_ptr,0);
    if (m_write_png_ptr) png_destroy_write_struct(&m_write_png_ptr,&m_info_ptr);
    if (m_fp) fclose(m_fp);
  }
};

bool Image::load_from_file(const char* path)
{
  std::ifstream f(path,std::ios::in|std::ios::binary);
  return load_png(f);
}

bool Image::save_to_file(const char* path) const
{
  {
    png_structp png_ptr = png_create_write_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
    if (!png_ptr) return false;
    struct_cleaner cleaner(0,png_ptr);
    FILE *fp = fopen(path, "wb");
    if (!fp) return false;
    cleaner.m_fp=fp;
    png_infop info_ptr = png_create_info_struct(png_ptr);
    if (!info_ptr) return false;
    cleaner.m_info_ptr=info_ptr;
    if (setjmp(png_jmpbuf(png_ptr))) return false;
    png_init_io(png_ptr, fp);
    if (setjmp(png_jmpbuf(png_ptr))) return false;
    png_set_IHDR(png_ptr, info_ptr, m_Width, m_Height,
                 8, PNG_COLOR_TYPE_RGBA, PNG_INTERLACE_NONE,
                 PNG_COMPRESSION_TYPE_BASE, PNG_FILTER_TYPE_BASE);
    png_write_info(png_ptr, info_ptr);
    if (setjmp(png_jmpbuf(png_ptr))) return false;

    std::vector<png_bytep> rows(m_Height);
    for(unsigned y=0;y<m_Height;++y) rows[y]=const_cast<png_bytep>(get_row(y));
    png_write_image(png_ptr, &rows[0]);
    if (setjmp(png_jmpbuf(png_ptr))) return false;
    png_write_end(png_ptr, NULL);
  }
  return true;
}

bool Image::load_png(std::istream& is)
{
  if (is.fail()) return false;
  byte header[8];
  is.read((char*)header,8);
  if (!png_check_sig(header,8)) return false;
  png_structp png_ptr = NULL;
  png_ptr = png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
  if(!png_ptr) return false;
  struct_cleaner cleaner(png_ptr,0);
  png_infop info_ptr = NULL;
  info_ptr = png_create_info_struct(png_ptr);
  if(!info_ptr) return false;
  cleaner.m_info_ptr=info_ptr;
  png_set_read_fn(png_ptr, &is, read_from_input_stream);
  png_set_sig_bytes(png_ptr,8);
  png_read_info(png_ptr, info_ptr);

  png_uint_32 width=0,height=0,pitch=0;
  int bpp=0,color_type=-1;
  png_uint_32 rc = png_get_IHDR(png_ptr, info_ptr,&width,&height,&bpp,&color_type,0,0,0);
  pitch=png_get_rowbytes(png_ptr, info_ptr);
  if (color_type!=PNG_COLOR_TYPE_RGB && color_type!=PNG_COLOR_TYPE_RGBA) return false;
  buffer_type row;
  if (color_type==PNG_COLOR_TYPE_RGB) row.resize(pitch);
  if (rc==1)
  {
    initialize(width,height);
    for(unsigned y=0;y<height;++y)
    {
      byte* ptr=get_row(y);
      if (color_type==PNG_COLOR_TYPE_RGB)
      {
        png_read_row(png_ptr, (png_bytep)(&row[0]), 0);
        for(unsigned x=0;x<width;++x)
        {
          for(int i=0;i<3;++i) ptr[x*4+i]=row[x*3+i];
          ptr[x*4+3]=255;
        }
      }
      else
        png_read_row(png_ptr, (png_bytep)ptr, 0);
    }
  }
  return true;
}

Image Image::cut(Rect r)
{
  r.intersect(get_rect());
  if (!r.valid()) 
    throw (xstring("Invalid rect: {} in image size: {}") << r << get_rect().get_size());
  Image res(r.get_width(),r.get_height());
  res.paste(*this,r);
  return res;
}


bool Image::prepare_copy(const Image& src, Rect& src_rect, Rect& dst_rect, const Point& dst_pt)
{
  if (!src_rect.valid()) src_rect=src.get_rect();
  else src_rect.intersect(src.get_rect());
  dst_rect=src_rect;
  dst_rect.move_to(dst_pt);
  dst_rect.intersect(get_rect());
  if (dst_rect.get_size() != src_rect.get_size())
  {
    Point tl=(dst_rect.top_left() - dst_pt)+src_rect.top_left();
    src_rect=Rect(tl,tl+dst_rect.get_size());
  }
  return dst_rect.valid();
}

void Image::paste(const Image& src, Rect src_rect, const Point& dst_pt)
{
  Rect dst_rect;
  if (prepare_copy(src,src_rect,dst_rect,dst_pt))
  {
    int n=dst_rect.get_width()*4;
    int sy=src_rect.top;
    int sx=src_rect.left;
    for(int y=dst_rect.top;y<dst_rect.bottom;++y,++sy)
    {
      const byte* src_row=src.get_row(sy)+(sx*4);
      byte* dst_row=get_row(y)+(dst_rect.left*4);
      std::copy(src_row,src_row+n,dst_row);
    }
  }
}

/** Source over destination.  Neither is premultiplied, so this is also correct when the
    destination is (partly) transparent */
inline void blend_pixel(const byte* src, byte* dst)
{
  int src_alpha=src[3];
  if (src_alpha==0) return;
  int dst_alpha=int(dst[3])*(255-src_alpha)/255;
  int alpha=src_alpha+dst_alpha;
  for(int i=0;i<3;++i)
    dst[i]=byte((src_alpha*src[i] + dst_alpha*dst[i] + alpha/2)/alpha);
  dst[3]=byte(alpha);
}

inline void blend(const byte* src, byte* dst, const Transform& trans)
{
  byte color[4];
  for(int i=0;i<4;++i) color[i]=trans.transform(src[i],i);
  blend_pixel(color,dst);
}

inline void blend(const byte* src, byte* dst, float src_alpha, float dst_alpha)
{
  for(int i=0;i<4;++i)
  {
    int s=int(src_alpha*src[i] + dst_alpha*dst[i]);
    dst[i]=byte(s<0?0:(s>255?255:s));
  }
}


void Image::blend_channel(const Image& src, Rect src_rect, const Point& dst_pt, const Transform& trans)
{
  Rect dst_rect;
  if (prepare_copy(src,src_rect,dst_rect,dst_pt))
  {
    int n=dst_rect.get_width();
    int sy=src_rect.top;
    int sx=src_rect.left;
    for(int y=dst_rect.top;y<dst_rect.bottom;++y,++sy)
    {
      const byte* src_row=src.get_row(sy)+(sx*4);
      byte* dst_row=get_row(y)+(dst_rect.left*4);
      for(int i=0;i<n;++i)
      {
        blend(src_row+4*i,dst_row+4*i,trans);
      }
    }
  }
}

void Image::blend_constant(const Image& src, Rect src_rect, const Point& dst_pt, float src_alpha, float dst_alpha)
{
  Rect dst_rect;
  if (prepare_copy(src,src_rect,dst_rect,dst_pt))
  {
    int n=dst_rect.get_width();
    int sy=src_rect.top;
    int sx=src_rect.left;
    for(int y=dst_rect.top;y<dst_rect.bottom;++y,++sy)
    {
      const byte* src_row=src.get_row(sy)+(sx*4);
      byte* dst_row=get_row(y)+(dst_rect.left*4);
      for(int i=0;i<n;++i)
      {
        blend(src_row+4*i,dst_row+4*i,src_alpha,dst_alpha);
      }
    }
  }
}

void Image::fill(Rect rect, unsigned color)
{
  rect.intersect(get_rect());
  for(int y=rect.top;y<rect.bottom;++y)
  {
    byte* row=get_row(y);
    unsigned* urow=reinterpret_cast<unsigned*>(row);
    std::fill_n(urow+rect.left,rect.get_width(),color);
    ++row;
  }
}

void filter(Image& image, const float* coef, Rect rect)
{
  if (rect == Rect(0, 0, 0, 0)) rect = image.get_rect();
  Image res(rect.get_size());
  for(int y=rect.top;y<(rect.bottom-2);++y)
  {
    unsigned* dst=res.get_urow(y-rect.top+1);
    const unsigned* rows[3];
    for(int i=0;i<3;++i) rows[i]=image.get_urow(y+i);
    for(int x=rect.left;x<(rect.right-2);++x)
    {
      fColor color;
      for(int i=0;i<3;++i)
      {
        for(int j=0;j<3;++j)
        {
          color.add(rows[i][x+j],coef[i*3+j]);
        }
      }
      dst[x-rect.left+1]=color.compose();
    }
  }
  Rect src=res.get_rect();
  src.inflate(-1);
  image.paste(res,src,rect.top_left()+Point(1,1));
}

void draw_button(Image& target, const Rect& rect, bool sunk, unsigned bg_color, unsigned hilight, unsigned lolight)
{
  target.fill(bg_color);
  unsigned colors[] = { hilight, lolight };
  int c=(sunk?1:0);
  target.fill(Rect(0,0,rect.get_width(),1),colors[c]);
  target.fill(Rect(0,0,1,rect.get_height()-1),colors[c]);
  target.fill(Rect(0,rect.get_height()-1,rect.get_width(),rect.get_height()),colors[c^1]);
  target.fill(Rect(rect.get_width()-1,1,rect.get_width(),rect.get_height()),colors[c^1]);
}

/** Blend a color over a pixel, given the signed distance of the pixel's center from the edge of
    the shape (negative is inside) */
inline void draw_edge_pixel(byte* dst, unsigned color, float distance)
{
  float coverage=Min(0.5f-distance,1.0f);
  if (coverage<=0) return;
  Color c(color);
  byte src[4]={ c.r, c.g, c.b, byte(c.a*coverage+0.5f) };
  blend_pixel(src,dst);
}

/** The pixels of the target that a shape with the given bounds can touch */
inline Rect get_pixel_bounds(const Image& target, const fRect& bounds)
{
  Rect res(int(std::floor(bounds.left)),int(std::floor(bounds.top)),int(std::ceil(bounds.right)),int(std::ceil(bounds.bottom)));
  return res.intersect(target.get_rect());
}

void draw_rounded_rect(Image& target, const fRect& rect, float radius, unsigned top_color, unsigned bottom_color)
{
  if (!rect.valid()) return;
  float half_width=rect.get_width()*0.5f, half_height=rect.get_height()*0.5f;
  radius=Min(radius,Min(half_width,half_height));
  Rect area=get_pixel_bounds(target,rect);
  for(int y=area.top;y<area.bottom;++y)
  {
    byte* row=target.get_row(y);
    float ypos=y+0.5f-rect.top;
    float ratio=Min(Max(ypos/rect.get_height(),0.0f),1.0f);
    unsigned color=mix_colors(top_color,bottom_color,ratio);
    float dy=std::fabs(ypos-half_height)-half_height+radius;
    for(int x=area.left;x<area.right;++x)
    {
      float dx=std::fabs(x+0.5f-rect.left-half_width)-half_width+radius;
      float outside=std::sqrt(sqr(Max(dx,0.0f))+sqr(Max(dy,0.0f)));
      float inside=Min(Max(dx,dy),0.0f);
      draw_edge_pixel(row+x*4,color,outside+inside-radius);
    }
  }
}

void draw_rounded_rect(Image& target, const fRect& rect, float radius, unsigned color)
{
  draw_rounded_rect(target,rect,radius,color,color);
}

void draw_smooth_line(Image& target, const fPoint& from, const fPoint& to, float width, unsigned color)
{
  fPoint d=to-from;
  float length2=d.x*d.x+d.y*d.y;
  fRect bounds(Min(from.x,to.x),Min(from.y,to.y),Max(from.x,to.x),Max(from.y,to.y));
  Rect area=get_pixel_bounds(target,bounds.inflate(width*0.5f+1));
  for(int y=area.top;y<area.bottom;++y)
  {
    byte* row=target.get_row(y);
    for(int x=area.left;x<area.right;++x)
    {
      fPoint p=fPoint(x+0.5f,y+0.5f)-from;
      float t=(length2>0 ? Min(Max((p.x*d.x+p.y*d.y)/length2,0.0f),1.0f) : 0.0f);
      float distance=std::sqrt(sqr(p.x-t*d.x)+sqr(p.y-t*d.y));
      draw_edge_pixel(row+x*4,color,distance-width*0.5f);
    }
  }
}

void draw_vertical_line(Image& target, const Point& from, const Point& to, unsigned color)
{
  if (to.y < from.y) draw_vertical_line(target, to, from, color);
  else
  {
    for (int y = from.y; y < to.y; ++y)
    {
      unsigned* row = target.get_urow(y);
      row[from.x] = color;
    }
  }
}

void draw_horizontal_line(Image& target, const Point& from, const Point& to, unsigned color)
{
  int x0 = Min(from.x, to.x);
  int x1 = Max(from.x, to.x);
  unsigned* row = target.get_urow(from.y);
  for (; x0 < x1;++x0)
    row[x0] = color;
}

void draw_line(Image& target, const Point& from, const Point& to, unsigned color)
{
  int dx = to.x - from.x;
  int dy = to.y - from.y;
  if (dx == 0) draw_vertical_line(target, from, to, color);
  else
  if (dy == 0) draw_horizontal_line(target, from, to, color);
  else
  {

  }
  int sx = (dx > 0 ? 1 : -1);
  int sy = (dy > 0 ? 1 : -1);
  double error = 0;
  if (abs(dx) > abs(dy))
  {
    double derr = abs(double(dy) / double(dx));
    int y = from.y;
    for (int x = from.x; x != to.x; x += sx)
    {
      unsigned* row = target.get_urow(y);
      row[x] = color;
      error += derr;
      if (error >= 0.5)
      {
        y += sy;
        error -= 1;
      }
    }
  }
  else
  {
    double derr = abs(double(dx) / double(dy));
    int x = from.x;
    for (int y = from.y; y != to.y; y += sy)
    {
      unsigned* row = target.get_urow(y);
      row[x] = color;
      error += derr;
      if (error >= 0.5)
      {
        x += sx;
        error -= 1;
      }
    }
  }
}


} // namespace OGUI

