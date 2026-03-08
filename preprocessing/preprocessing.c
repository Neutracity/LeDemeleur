#include "preprocessing.h"
#include <err.h>
#include <gtk/gtk.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define PI 3.14159265

// --- 1. WINDOW & IMAGE ---

GtkWidget *open_window(const char *titre, int largeur, int hauteur) {
  GtkWidget *window;
  window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
  gtk_window_set_title(GTK_WINDOW(window), titre);
  gtk_window_set_default_size(GTK_WINDOW(window), largeur, hauteur);
  g_signal_connect(window, "destroy", G_CALLBACK(gtk_main_quit), NULL);
  return window;
}

GtkWidget *load_pic(const char *file_name) {
  FILE *file;
  if ((file = fopen(file_name, "r"))) {
    fclose(file);
  } else {
    errx(EXIT_FAILURE, "The file does not exist");
  }

  GtkWidget *image;
  image = gtk_image_new_from_file(file_name);
  return image;
}

// --- 2. COLOR PROCESSING AND GREY ---

GtkWidget *turn_gray(GtkWidget *image) {
  const GdkPixbuf *pb = gtk_image_get_pixbuf(GTK_IMAGE(image));
  int width = gdk_pixbuf_get_width(pb);
  int height = gdk_pixbuf_get_height(pb);

  int rowstride = gdk_pixbuf_get_rowstride(pb);
  int src_channels = gdk_pixbuf_get_n_channels(pb);
  guchar *pixels = gdk_pixbuf_get_pixels(pb);

  GdkPixbuf *newPb = gdk_pixbuf_new(GDK_COLORSPACE_RGB, TRUE, 8, width, height);
  guchar *newPixels = gdk_pixbuf_get_pixels(newPb);
  int newRowstride = gdk_pixbuf_get_rowstride(newPb);
  int dest_channels = gdk_pixbuf_get_n_channels(newPb);

  gdk_pixbuf_fill(newPb, 0xffffffff);

  for (int h = 0; h < height; h++) {
    for (int w = 0; w < width; w++) {
      guchar *p = pixels + h * rowstride + w * src_channels;
      guchar red = p[0];
      guchar green = p[1];
      guchar blue = p[2];

      guchar gray = (guchar)(red * 0.3 + green * 0.59 + blue * 0.11);

      guchar *nP = newPixels + h * newRowstride + w * dest_channels;
      nP[0] = gray;
      nP[1] = gray;
      nP[2] = gray;
      nP[3] = 255;
    }
  }
  return gtk_image_new_from_pixbuf(newPb);
}

int compare_guchar(const void *a, const void *b) {
  return (*(guchar *)a - *(guchar *)b);
}

void median_filter(guchar *pixels, int w, int h, int rowstride,
                   int n_channels) {
  guchar *temp_pixels = malloc(h * rowstride);
  memcpy(temp_pixels, pixels, h * rowstride);

  int kernel_size = 3;
  int offset = kernel_size / 2;
  guchar window[9];

  for (int y = 0; y < h; y++) {
    for (int x = 0; x < w; x++) {
      int count = 0;
      for (int ky = -offset; ky <= offset; ky++) {
        int ny = y + ky;
        if (ny >= 0 && ny < h) {
          for (int kx = -offset; kx <= offset; kx++) {
            int nx = x + kx;
            if (nx >= 0 && nx < w) {
              guchar *p = temp_pixels + ny * rowstride + nx * n_channels;
              window[count++] = p[0];
            }
          }
        }
      }

      if (count > 0) {
        qsort(window, count, sizeof(guchar), compare_guchar);
        guchar val = window[count / 2];

        int idx = y * rowstride + x * n_channels;
        pixels[idx] = val;
        pixels[idx + 1] = val;
        pixels[idx + 2] = val;
      }
    }
  }
  free(temp_pixels);
}

void maximize_contrast(guchar *pixels, int width, int height, int rowstride,
                       int n_channels) {
  int min_val = 255;
  int max_val = 0;

  for (int y = 0; y < height; y++) {
    for (int x = 0; x < width; x++) {
      guchar val = pixels[y * rowstride + x * n_channels];
      if (val < min_val)
        min_val = val;
      if (val > max_val)
        max_val = val;
    }
  }

  if (max_val <= min_val)
    return;

  for (int y = 0; y < height; y++) {
    for (int x = 0; x < width; x++) {
      int idx = y * rowstride + x * n_channels;
      guchar val = pixels[idx];

      int stretched =
          (int)(((double)(val - min_val) / (max_val - min_val)) * 255.0);

      if (stretched < 0)
        stretched = 0;
      if (stretched > 255)
        stretched = 255;

      pixels[idx] = (guchar)stretched;
      pixels[idx + 1] = (guchar)stretched;
      pixels[idx + 2] = (guchar)stretched;
    }
  }
}

// --- 3. DETECTION & ROTATION (Hough) ---

GtkWidget *otsu(GtkWidget *image) {
  const GdkPixbuf *pb = gtk_image_get_pixbuf(GTK_IMAGE(image));
  int w = gdk_pixbuf_get_width(pb);
  int h = gdk_pixbuf_get_height(pb);

  int rowstride = gdk_pixbuf_get_rowstride(pb);
  int src_channels = gdk_pixbuf_get_n_channels(pb);
  guchar *pixels = gdk_pixbuf_get_pixels(pb);

  GdkPixbuf *newPb = gdk_pixbuf_new(GDK_COLORSPACE_RGB, TRUE, 8, w, h);
  guchar *newPixels = gdk_pixbuf_get_pixels(newPb);
  int newRowstride = gdk_pixbuf_get_rowstride(newPb);
  int dest_channels = gdk_pixbuf_get_n_channels(newPb);

  gdk_pixbuf_fill(newPb, 0xffffffff);

  unsigned long histogram[256] = {0};
  int tot_pixels = 0;

  for (int y = 0; y < h; y++) {
    for (int x = 0; x < w; x++) {
      guchar val = pixels[y * rowstride + x * src_channels];
      histogram[val]++;
      tot_pixels++;
    }
  }

  double prob[256];
  for (int i = 0; i < 256; i++)
    prob[i] = (double)histogram[i] / tot_pixels;

  double mean_total = 0.0;
  for (int i = 0; i < 256; i++)
    mean_total += i * prob[i];

  double max_var = 0.0;
  int threshold = 0;
  double wB = 0.0;
  double mB = 0.0;

  for (int t = 0; t < 256; t++) {
    wB += prob[t];
    if (wB == 0)
      continue;
    double wF = 1.0 - wB;
    if (wF == 0)
      break;
    mB += t * prob[t];
    double mF = (mean_total - mB) / wF;
    double mB_mean = mB / wB;
    double var_between = wB * wF * pow(mB_mean - mF, 2);
    if (var_between > max_var) {
      max_var = var_between;
      threshold = t;
    }
  }

  threshold = threshold + 5;
  if (threshold > 255)
    threshold = 255;

  for (int y = 0; y < h; y++) {
    for (int x = 0; x < w; x++) {
      guchar val = pixels[y * rowstride + x * src_channels];
      guchar *nP = newPixels + y * newRowstride + x * dest_channels;
      if (val < threshold) {
        nP[0] = 0;
        nP[1] = 0;
        nP[2] = 0;
      } else {
        nP[0] = 255;
        nP[1] = 255;
        nP[2] = 255;
      }
      nP[3] = 255;
    }
  }
  return gtk_image_new_from_pixbuf(newPb);
}

GtkWidget *edgeDetection(GtkWidget *image) {
  const GdkPixbuf *pb = gtk_image_get_pixbuf(GTK_IMAGE(image));
  guchar *pixels = gdk_pixbuf_get_pixels(pb);

  int height = gdk_pixbuf_get_height(pb);
  int width = gdk_pixbuf_get_width(pb);
  int n_channels = gdk_pixbuf_get_n_channels(pb);
  int rowstride = gdk_pixbuf_get_rowstride(pb);

  GdkPixbuf *newPb =
      gdk_pixbuf_scale_simple(pb, width, height, GDK_INTERP_BILINEAR);
  guchar *newPixels = gdk_pixbuf_get_pixels(newPb);
  gdk_pixbuf_fill(newPb, 0x000000ff);

  for (int y = 1; y < height - 1; y++) {
    for (int x = 1; x < width - 1; x++) {
      guchar *curr = pixels + y * rowstride + x * n_channels;
      if (curr[0] == 0) {
        if (*(pixels + (y - 1) * rowstride + x * n_channels) == 255 ||
            *(pixels + (y + 1) * rowstride + x * n_channels) == 255 ||
            *(pixels + y * rowstride + (x - 1) * n_channels) == 255 ||
            *(pixels + y * rowstride + (x + 1) * n_channels) == 255) {
          guchar *nP = newPixels + y * rowstride + x * n_channels;
          nP[0] = 255;
          nP[1] = 255;
          nP[2] = 255;
        }
      }
    }
  }
  return gtk_image_new_from_pixbuf(newPb);
}

HoughResult houghTransform(GtkWidget *edgeImage) {
  const GdkPixbuf *pb = gtk_image_get_pixbuf(GTK_IMAGE(edgeImage));
  guchar *pixels = gdk_pixbuf_get_pixels(pb);

  int H = gdk_pixbuf_get_height(pb);
  int W = gdk_pixbuf_get_width(pb);
  int n_channels = gdk_pixbuf_get_n_channels(pb);
  int rowstride = gdk_pixbuf_get_rowstride(pb);

  double houghInterval = PI / 180.0;
  int maxRho = (int)sqrt(W * W + H * H);
  int numRho = 2 * maxRho;
  int numTheta = 180;

  int *accumulator = (int *)calloc(numRho * numTheta, sizeof(int));
  double cosTable[180], sinTable[180];
  for (int t = 0; t < 180; t++) {
    double rad = t * houghInterval;
    cosTable[t] = cos(rad);
    sinTable[t] = sin(rad);
  }

  for (int y = 0; y < H; y++) {
    for (int x = 0; x < W; x++) {
      if (*(pixels + y * rowstride + x * n_channels) == 255) {
        for (int t = 0; t < 180; t++) {
          double rhoVal = x * cosTable[t] + y * sinTable[t];
          int rhoIdx = (int)rhoVal + maxRho;
          if (rhoIdx >= 0 && rhoIdx < numRho) {
            accumulator[rhoIdx * numTheta + t]++;
          }
        }
      }
    }
  }

  int maxVotes = 0;
  int bestThetaIndex = 0;

  for (int r = 0; r < numRho; r++) {
    for (int t = 0; t < numTheta; t++) {
      int votes = accumulator[r * numTheta + t];
      if (votes > maxVotes) {
        maxVotes = votes;
        bestThetaIndex = t;
      }
    }
  }

  free(accumulator);
  HoughResult res;
  res.maxVotes = maxVotes;
  res.bestTheta = bestThetaIndex;
  return res;
}

void bilinear_interpolation(guchar *pixels, int n_channels, int rowstride,
                            double x, double y, guchar *r, guchar *g,
                            guchar *b) {
  int x0 = (int)floor(x);
  int y0 = (int)floor(y);
  int x1 = x0 + 1;
  int y1 = y0 + 1;

  double dx = x - x0;
  double dy = y - y0;

  guchar r00, g00, b00, r10, g10, b10, r01, g01, b01, r11, g11, b11;

  guchar *p = pixels + y0 * rowstride + x0 * n_channels;
  r00 = p[0];
  g00 = p[1];
  b00 = p[2];

  guchar *p1 = pixels + y1 * rowstride + x0 * n_channels;
  r10 = p1[0];
  g10 = p1[1];
  b10 = p1[2];

  guchar *p2 = pixels + y0 * rowstride + x1 * n_channels;
  r01 = p2[0];
  g01 = p2[1];
  b01 = p2[2];

  guchar *p3 = pixels + y1 * rowstride + x1 * n_channels;
  r11 = p3[0];
  g11 = p3[1];
  b11 = p3[2];

  *r = (guchar)((1 - dx) * (1 - dy) * r00 + dx * (1 - dy) * r10 +
                (1 - dx) * dy * r01 + dx * dy * r11);
  *g = (guchar)((1 - dx) * (1 - dy) * g00 + dx * (1 - dy) * g10 +
                (1 - dx) * dy * g01 + dx * dy * g11);
  *b = (guchar)((1 - dx) * (1 - dy) * b00 + dx * (1 - dy) * b10 +
                (1 - dx) * dy * b01 + dx * dy * b11);
}

GtkWidget *rotate(GtkWidget *image, double angle_degrees) {
  const GdkPixbuf *pb = gtk_image_get_pixbuf(GTK_IMAGE(image));
  guchar *pixels = gdk_pixbuf_get_pixels(pb);

  int height = gdk_pixbuf_get_height(pb);
  int width = gdk_pixbuf_get_width(pb);
  int n_channels = gdk_pixbuf_get_n_channels(pb);
  int rowstride = gdk_pixbuf_get_rowstride(pb);

  double angle = angle_degrees * M_PI / 180.0;
  double cos_a = cos(angle);
  double sin_a = sin(angle);

  double cx = width / 2.0;
  double cy = height / 2.0;

  double corners[4][2] = {{-cx, -cy},
                          {width - cx, -cy},
                          {width - cx, height - cy},
                          {-cx, height - cy}};
  double min_x = 1e9, max_x = -1e9, min_y = 1e9, max_y = -1e9;

  for (int i = 0; i < 4; i++) {
    double x = corners[i][0] * cos_a - corners[i][1] * sin_a;
    double y = corners[i][0] * sin_a + corners[i][1] * cos_a;
    if (x < min_x)
      min_x = x;
    if (x > max_x)
      max_x = x;
    if (y < min_y)
      min_y = y;
    if (y > max_y)
      max_y = y;
  }

  int new_w = (int)ceil(max_x - min_x);
  int new_h = (int)ceil(max_y - min_y);
  double new_cx = new_w / 2.0;
  double new_cy = new_h / 2.0;

  GdkPixbuf *newPb =
      gdk_pixbuf_scale_simple(pb, new_w, new_h, GDK_INTERP_BILINEAR);
  guchar *newPixels = gdk_pixbuf_get_pixels(newPb);
  int new_n_channels = gdk_pixbuf_get_n_channels(newPb);
  int new_rowstride = gdk_pixbuf_get_rowstride(newPb);

  gdk_pixbuf_fill(newPb, 0xffffffff);

  for (int ny = 0; ny < new_h; ny++) {
    for (int nx = 0; nx < new_w; nx++) {
      double x = (nx - new_cx) * cos_a + (ny - new_cy) * sin_a + cx;
      double y = -(nx - new_cx) * sin_a + (ny - new_cy) * cos_a + cy;

      if (x >= 0.0 && x < width - 1.001 && y >= 0.0 && y < height - 1.001) {
        guchar r, g, b;
        bilinear_interpolation(pixels, n_channels, rowstride, x, y, &r, &g, &b);
        guchar *nP = newPixels + ny * new_rowstride + nx * new_n_channels;
        nP[0] = r;
        nP[1] = g;
        nP[2] = b;
      }
    }
  }
  return gtk_image_new_from_pixbuf(newPb);
}

// --- 4. SAUVOLA ---

void compute_integral_images(guchar *pixels, int w, int h, int rowstride,
                             int n_channels, double *sum, double *sq_sum) {
  for (int y = 0; y < h; y++) {
    double row_sum = 0;
    double row_sq_sum = 0;

    for (int x = 0; x < w; x++) {
      guchar val = pixels[y * rowstride + x * n_channels];

      row_sum += val;
      row_sq_sum += val * val;

      if (y == 0) {
        sum[x] = row_sum;
        sq_sum[x] = row_sq_sum;
      } else {
        sum[y * w + x] = row_sum + sum[(y - 1) * w + x];
        sq_sum[y * w + x] = row_sq_sum + sq_sum[(y - 1) * w + x];
      }
    }
  }
}

GtkWidget *sauvola_threshold(GtkWidget *image) {
  const GdkPixbuf *pb = gtk_image_get_pixbuf(GTK_IMAGE(image));
  int w = gdk_pixbuf_get_width(pb);
  int h = gdk_pixbuf_get_height(pb);
  int rowstride = gdk_pixbuf_get_rowstride(pb);
  int n_channels = gdk_pixbuf_get_n_channels(pb);
  guchar *pixels = gdk_pixbuf_get_pixels(pb);

  GdkPixbuf *newPb = gdk_pixbuf_new(GDK_COLORSPACE_RGB, TRUE, 8, w, h);
  guchar *newPixels = gdk_pixbuf_get_pixels(newPb);
  int newRowstride = gdk_pixbuf_get_rowstride(newPb);
  int dest_channels = gdk_pixbuf_get_n_channels(newPb);
  gdk_pixbuf_fill(newPb, 0xffffffff);

  double *sum = calloc(w * h, sizeof(double));
  double *sq_sum = calloc(w * h, sizeof(double));

  compute_integral_images(pixels, w, h, rowstride, n_channels, sum, sq_sum);

  int window = 21;
  double k = 0.2;
  int whalf = window / 2;

  for (int y = 0; y < h; y++) {
    for (int x = 0; x < w; x++) {
      int xmin = (x - whalf < 0) ? 0 : x - whalf;
      int xmax = (x + whalf >= w) ? w - 1 : x + whalf;
      int ymin = (y - whalf < 0) ? 0 : y - whalf;
      int ymax = (y + whalf >= h) ? h - 1 : y + whalf;

      double A = (xmin > 0 && ymin > 0) ? sum[(ymin - 1) * w + (xmin - 1)] : 0;
      double B = (ymin > 0) ? sum[(ymin - 1) * w + xmax] : 0;
      double C = (xmin > 0) ? sum[ymax * w + (xmin - 1)] : 0;
      double D = sum[ymax * w + xmax];
      double local_sum = D - B - C + A;

      double sq_A =
          (xmin > 0 && ymin > 0) ? sq_sum[(ymin - 1) * w + (xmin - 1)] : 0;
      double sq_B = (ymin > 0) ? sq_sum[(ymin - 1) * w + xmax] : 0;
      double sq_C = (xmin > 0) ? sq_sum[ymax * w + (xmin - 1)] : 0;
      double sq_D = sq_sum[ymax * w + xmax];
      double local_sq_sum = sq_D - sq_B - sq_C + sq_A;

      int count = (xmax - xmin + 1) * (ymax - ymin + 1);
      double mean = local_sum / count;
      double variance = (local_sq_sum / count) - (mean * mean);
      double std_dev = sqrt(variance > 0 ? variance : 0);

      double threshold = mean * (1.0 + k * ((std_dev / 128.0) - 1.0));

      guchar val = pixels[y * rowstride + x * n_channels];
      guchar *nP = newPixels + y * newRowstride + x * dest_channels;

      if (val < threshold) {
        nP[0] = 0;
        nP[1] = 0;
        nP[2] = 0;
      } else {
        nP[0] = 255;
        nP[1] = 255;
        nP[2] = 255;
      }
      nP[3] = 255;
    }
  }
  free(sum);
  free(sq_sum);
  return gtk_image_new_from_pixbuf(newPb);
}

// --- 5. AREA FILTER ---

int count_component_pixels(guchar *pixels, int *visited, int x, int y, int w,
                           int h, int rowstride, int n_channels) {
  if (x < 0 || x >= w || y < 0 || y >= h || visited[y * w + x])
    return 0;
  if (pixels[y * rowstride + x * n_channels] > 128)
    return 0;

  visited[y * w + x] = 1;
  int count = 1;

  for (int ky = -1; ky <= 1; ky++) {
    for (int kx = -1; kx <= 1; kx++) {
      if (kx == 0 && ky == 0)
        continue;
      count += count_component_pixels(pixels, visited, x + kx, y + ky, w, h,
                                      rowstride, n_channels);
    }
  }
  return count;
}

void erase_component(guchar *pixels, int x, int y, int w, int h, int rowstride,
                     int n_channels) {
  if (x < 0 || x >= w || y < 0 || y >= h)
    return;

  guchar *p = pixels + y * rowstride + x * n_channels;
  if (p[0] > 128)
    return;

  p[0] = 255;
  p[1] = 255;
  p[2] = 255;

  for (int ky = -1; ky <= 1; ky++) {
    for (int kx = -1; kx <= 1; kx++) {
      if (kx == 0 && ky == 0)
        continue;
      erase_component(pixels, x + kx, y + ky, w, h, rowstride, n_channels);
    }
  }
}

void filter_small_components(guchar *pixels, int w, int h, int rowstride,
                             int n_channels) {
  int *visited = calloc(w * h, sizeof(int));
  int min_size = 8;

  for (int y = 0; y < h; y++) {
    for (int x = 0; x < w; x++) {
      if (pixels[y * rowstride + x * n_channels] < 128 &&
          visited[y * w + x] == 0) {
        int count = count_component_pixels(pixels, visited, x, y, w, h,
                                           rowstride, n_channels);
        if (count < min_size) {
          erase_component(pixels, x, y, w, h, rowstride, n_channels);
        }
      }
    }
  }
  free(visited);
}

// --- PIPELINE ---

void preprocess_pipeline(char *picture) {
  GtkWidget *image = load_pic(picture);

  GtkWidget *grayImage = turn_gray(image);

  const GdkPixbuf *pbGray = gtk_image_get_pixbuf(GTK_IMAGE(grayImage));
  int w = gdk_pixbuf_get_width(pbGray);
  int h = gdk_pixbuf_get_height(pbGray);
  int rs = gdk_pixbuf_get_rowstride(pbGray);
  int cn = gdk_pixbuf_get_n_channels(pbGray);
  guchar *pixelsGray = gdk_pixbuf_get_pixels(pbGray);

  median_filter(pixelsGray, w, h, rs, cn);

  GtkWidget *tempForHough = otsu(grayImage);
  GtkWidget *edgeImage = edgeDetection(tempForHough);
  HoughResult hRes = houghTransform(edgeImage);

  double skewAngle = 0.0;
  if (hRes.bestTheta <= 45 || hRes.bestTheta > 135) {
    if (hRes.bestTheta <= 45)
      skewAngle = hRes.bestTheta;
    else
      skewAngle = hRes.bestTheta - 180;
  } else {
    skewAngle = hRes.bestTheta - 90;
  }

  if (skewAngle != 0) {
    GtkWidget *rotatedGray = rotate(grayImage, -skewAngle);
    grayImage = rotatedGray;
  }

  const GdkPixbuf *pbProcess = gtk_image_get_pixbuf(GTK_IMAGE(grayImage));
  w = gdk_pixbuf_get_width(pbProcess);
  h = gdk_pixbuf_get_height(pbProcess);
  rs = gdk_pixbuf_get_rowstride(pbProcess);
  cn = gdk_pixbuf_get_n_channels(pbProcess);
  guchar *pixelsProcess = gdk_pixbuf_get_pixels(pbProcess);

  maximize_contrast(pixelsProcess, w, h, rs, cn);

  GtkWidget *binaryImage = sauvola_threshold(grayImage);

  const GdkPixbuf *pbBin = gtk_image_get_pixbuf(GTK_IMAGE(binaryImage));
  guchar *pixelsBin = gdk_pixbuf_get_pixels(pbBin);
  int rsBin = gdk_pixbuf_get_rowstride(pbBin);
  int cnBin = gdk_pixbuf_get_n_channels(pbBin);
  int wBin = gdk_pixbuf_get_width(pbBin);
  int hBin = gdk_pixbuf_get_height(pbBin);

  filter_small_components(pixelsBin, wBin, hBin, rsBin, cnBin);

  image = binaryImage;

  GdkPixbuf *pbSave = gtk_image_get_pixbuf(GTK_IMAGE(image));
  gdk_pixbuf_save(pbSave, "result.png", "png", NULL, NULL);
}
