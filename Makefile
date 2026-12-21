TARGET := iphone:clang:latest:15.0
ARCHS := arm64 arm64e
THEOS_PACKAGE_SCHEME ?= roothide

include $(THEOS)/makefiles/common.mk

TWEAK_NAME = PhoneHubPatch
PhoneHubPatch_FILES = Tweak.m
PhoneHubPatch_CFLAGS = -fobjc-arc -Wall -Wextra
PhoneHubPatch_FRAMEWORKS = Foundation CallKit
PhoneHubPatch_LIBRARIES = substrate
include $(THEOS_MAKE_PATH)/tweak.mk
