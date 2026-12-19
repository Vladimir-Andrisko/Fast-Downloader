TEMPLATE = subdirs

SUBDIRS += \
    Common \
    IPv4Client \
    IPv6Client \
    Server

IPv4Client.depends = Common
IPv6Client.depends = Common
Server.depends = Common