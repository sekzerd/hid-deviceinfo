TEMPLATE = subdirs

CONFIG += ordered warn_off

SUBDIRS = hid app

hid.file = src/hid/hid.pro
app.file = src/app/app.pro

app.depends = hid
