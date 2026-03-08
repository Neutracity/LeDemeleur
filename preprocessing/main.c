#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <err.h>
#include "preprocessing.h"

int main(int argc, char *argv[])
{
    gtk_init(&argc, &argv);


    if (argc > 1 && argc < 5)
    {
        GtkWidget* image = load_pic(argv[1]);

        GtkWidget* grayImage = turn_gray(image);

        const GdkPixbuf *pbGray = gtk_image_get_pixbuf(GTK_IMAGE(grayImage));
        int w = gdk_pixbuf_get_width(pbGray);
        int h = gdk_pixbuf_get_height(pbGray);
        int rs = gdk_pixbuf_get_rowstride(pbGray);
        int cn = gdk_pixbuf_get_n_channels(pbGray);
        guchar *pixelsGray = gdk_pixbuf_get_pixels(pbGray);

        median_filter(pixelsGray, w, h, rs, cn);

        GtkWidget* tempForHough = otsu(grayImage);
        GtkWidget* edgeImage = edgeDetection(tempForHough);
        HoughResult hRes = houghTransform(edgeImage);

        double skewAngle = 0.0;
        if (hRes.bestTheta <= 45 || hRes.bestTheta > 135) {
            if (hRes.bestTheta <= 45) skewAngle = hRes.bestTheta;
            else skewAngle = hRes.bestTheta - 180;
        } else {
            skewAngle = hRes.bestTheta - 90;
        }

        if (skewAngle != 0) {
            GtkWidget* rotatedGray = rotate(grayImage, -skewAngle);
            grayImage = rotatedGray;
        }
        const GdkPixbuf *pbProcess = gtk_image_get_pixbuf(GTK_IMAGE(grayImage));
        w = gdk_pixbuf_get_width(pbProcess);
        h = gdk_pixbuf_get_height(pbProcess);
        rs = gdk_pixbuf_get_rowstride(pbProcess);
        cn = gdk_pixbuf_get_n_channels(pbProcess);
        guchar *pixelsProcess = gdk_pixbuf_get_pixels(pbProcess);

        maximize_contrast(pixelsProcess, w, h, rs, cn);

        GtkWidget* binaryImage = sauvola_threshold(grayImage);

        const GdkPixbuf *pbBin = gtk_image_get_pixbuf(GTK_IMAGE(binaryImage));
        guchar *pixelsBin = gdk_pixbuf_get_pixels(pbBin);
        int rsBin = gdk_pixbuf_get_rowstride(pbBin);
        int cnBin = gdk_pixbuf_get_n_channels(pbBin);
        int wBin = gdk_pixbuf_get_width(pbBin);
        int hBin = gdk_pixbuf_get_height(pbBin);

        filter_small_components(pixelsBin, wBin, hBin, rsBin, cnBin);

        image = binaryImage;

        if (argc > 2 && strcmp(argv[2], "save") == 0)
        {
            GdkPixbuf *pbSave = gtk_image_get_pixbuf(GTK_IMAGE(image));
            gdk_pixbuf_save(pbSave, "result.png", "png", NULL, NULL);
        }
        else if (argc > 3 && strcmp(argv[3], "save") == 0)
        {
            GdkPixbuf *pbSave = gtk_image_get_pixbuf(GTK_IMAGE(image));
            gdk_pixbuf_save(pbSave, "result.png", "png", NULL, NULL);
        }

        const GdkPixbuf *pb = gtk_image_get_pixbuf(GTK_IMAGE(image));
        GtkWidget* window = open_window("OCR Result", gdk_pixbuf_get_width(pb), gdk_pixbuf_get_height(pb));
        gtk_container_add(GTK_CONTAINER(window), image);
        gtk_widget_show_all(window);
        gtk_main();
        return 0;
    }
    errx(EXIT_FAILURE, "Usage: ./preprocessing <image> [save]");


    preprocess_pipeline(argv[1]);

    GtkWidget* image = load_pic("result.png");

    const GdkPixbuf *pb = gtk_image_get_pixbuf(GTK_IMAGE(image));
    GtkWidget* window = open_window("OCR Result", gdk_pixbuf_get_width(pb), gdk_pixbuf_get_height(pb));
    gtk_container_add(GTK_CONTAINER(window), image);
    gtk_widget_show_all(window);
    gtk_main();
    return 0;
}
