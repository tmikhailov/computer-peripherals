#include <libusb.h>
#include <stdio.h>

void printdev(libusb_device *dev);

int main() {
    libusb_device **devs;
    libusb_context *ctx = NULL;
    int r;
    ssize_t cnt, i;

    r = libusb_init(&ctx);
    if (r < 0) {
        fprintf(stderr, "Ошибка: инициализация не выполнена, код: %d\n", r);
        return 1;
    }

    libusb_set_debug(ctx, 3);

    cnt = libusb_get_device_list(ctx, &devs);
    if (cnt < 0) {
        fprintf(stderr, "Ошибка: список USB устройств не получен\n");
        return 1;
    }

    for (i = 0; i < cnt; i++) {
        printdev(devs[i]);
    }

    libusb_free_device_list(devs, 1);
    libusb_exit(ctx);
    return 0;
}

void printdev(libusb_device *dev) {
    libusb_device_descriptor desc;
    int r = libusb_get_device_descriptor(dev, &desc);
    if (r < 0) {
        fprintf(stderr, "Ошибка: дескриптор устройства не получен, код: %d\n", r);
        return;
    }

    printf("Class: %.2X Vendor: %.4X  Product: %.4X Serial: ", desc.bDeviceClass, desc.idVendor, desc.idProduct);

    if (desc.iSerialNumber == 0) {
        printf("\n");
        return;
    }

    libusb_device_handle *h = NULL;
    r = libusb_open(dev, &h);
    if (r != 0) {
        printf("\n");
        return;
    }

    unsigned char serial[256];
    r = libusb_get_string_descriptor_ascii(h, desc.iSerialNumber, serial, sizeof(serial));
    if (r > 0) {
        printf("%s", serial);
    }
    printf("\n");

    libusb_close(h);
}
