#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/device.h>
#include <linux/uaccess.h> // copy_to_user / copy_from_user
#include <linux/mutex.h>

#define DEVICE_NAME "mychardev"
#define CLASS_NAME  "mychar"
#define BUFFER_SIZE 256

MODULE_LICENSE("GPL");
MODULE_AUTHOR("YourName");
MODULE_DESCRIPTION("My upgraded char driver");
MODULE_VERSION("1.0");

static int majorNumber;
static char message[BUFFER_SIZE] = {0};
static size_t message_size = 0;
static struct class*  mycharClass  = NULL;
static struct device* mycharDevice = NULL;
static DEFINE_MUTEX(my_mutex); // mutex 初始化

// --- forward declarations ---
static int     dev_open(struct inode *, struct file *);
static int     dev_release(struct inode *, struct file *);
static ssize_t dev_read(struct file *, char __user *, size_t, loff_t *);
static ssize_t dev_write(struct file *, const char __user *, size_t, loff_t *);

static struct file_operations fops =
{
    .open = dev_open,
    .read = dev_read,
    .write = dev_write,
    .release = dev_release,
};

// --- open / release ---
static int dev_open(struct inode *inodep, struct file *filep){
    printk(KERN_INFO "mychardev: Device opened\n");
    return 0;
}

static int dev_release(struct inode *inodep, struct file *filep){
    printk(KERN_INFO "mychardev: Device successfully closed\n");
    return 0;
}

// --- read with partial support ---
static ssize_t dev_read(struct file *filep, char __user *buffer, size_t len, loff_t *offset)
{
    ssize_t bytes_to_read;

    mutex_lock(&my_mutex);

    if (*offset >= message_size) {
        mutex_unlock(&my_mutex);
        return 0; // EOF
    }

    bytes_to_read = message_size - *offset;
    if (bytes_to_read > len)
        bytes_to_read = len;

    if (copy_to_user(buffer, message + *offset, bytes_to_read)) {
        mutex_unlock(&my_mutex);
        return -EFAULT;
    }

    *offset += bytes_to_read;

    printk(KERN_INFO "mychardev: Sent %zd bytes to user\n", bytes_to_read);

    mutex_unlock(&my_mutex);

    return bytes_to_read;
}

// --- write with partial support ---
static ssize_t dev_write(struct file *filep, const char __user *buffer, size_t len, loff_t *offset)
{
    ssize_t bytes_to_write;

    mutex_lock(&my_mutex);

    bytes_to_write = len;
    if (bytes_to_write > BUFFER_SIZE)
        bytes_to_write = BUFFER_SIZE;

    if (copy_from_user(message, buffer, bytes_to_write)) {
        mutex_unlock(&my_mutex);
        return -EFAULT;
    }

    message_size = bytes_to_write;

    printk(KERN_INFO "mychardev: Received %zd bytes from user\n", message_size);

    mutex_unlock(&my_mutex);

    return bytes_to_write;
}

// --- module init / exit ---
static int __init mychardev_init(void){
    printk(KERN_INFO "mychardev: Initializing the device\n");

    // 動態註冊 major number
    majorNumber = register_chrdev(0, DEVICE_NAME, &fops);
    if (majorNumber < 0){
        printk(KERN_ALERT "mychardev failed to register a major number\n");
        return majorNumber;
    }

    // 建立 class
    mycharClass = class_create(CLASS_NAME);
    if (IS_ERR(mycharClass)){
        unregister_chrdev(majorNumber, DEVICE_NAME);
        printk(KERN_ALERT "Failed to register device class\n");
        return PTR_ERR(mycharClass);
    }

    // 建立 device
    mycharDevice = device_create(mycharClass, NULL, MKDEV(majorNumber, 0), NULL, DEVICE_NAME);
    if (IS_ERR(mycharDevice)){
        class_destroy(mycharClass);
        unregister_chrdev(majorNumber, DEVICE_NAME);
        printk(KERN_ALERT "Failed to create the device\n");
        return PTR_ERR(mycharDevice);
    }

    mutex_init(&my_mutex);

    printk(KERN_INFO "mychardev: Device class created correctly with major number %d\n", majorNumber);
    return 0;
}

static void __exit mychardev_exit(void){
    device_destroy(mycharClass, MKDEV(majorNumber, 0));
    class_unregister(mycharClass);
    class_destroy(mycharClass);
    unregister_chrdev(majorNumber, DEVICE_NAME);

    printk(KERN_INFO "mychardev: Goodbye from the LKM!\n");
}

module_init(mychardev_init);
module_exit(mychardev_exit);
