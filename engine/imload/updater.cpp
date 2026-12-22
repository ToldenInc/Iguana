/*
    Large image displaying library.

    Copyright (C) 2004 Maks Orlovich (maksim@kde.org)

    Permission is hereby granted, free of charge, to any person obtaining a copy
    of this software and associated documentation files (the "Software"), to deal
    in the Software without restriction, including without limitation the rights
    to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
    copies of the Software, and to permit persons to whom the Software is
    furnished to do so, subject to the following conditions:

    The above copyright notice and this permission notice shall be included in
    all copies or substantial portions of the Software.

    THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
    IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
    FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.  IN NO EVENT SHALL THE
    AUTHORS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN
    AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
    CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

*/

#include "updater.h"

#include <assert.h>

#include <QTimer>
#include "image.h"

namespace khtmlImLoad
{

/**
 We keep 10 separate tables for each of ten 100ms portions of a second.
 Each entry is scheduled to be delivered 5 slots ahead
*/

Updater::Updater()
{
    timePortion = 0;

    updatePusher = new QTimer(this);
    updatePusher->setSingleShot(true);
    connect(updatePusher, SIGNAL(timeout()),
            this,         SLOT(pushUpdates()));
}

void Updater::haveUpdates(Image *frame)
{
    assert(frame);
    int schedulePortion = (timePortion + 1) % 10;
    frames[schedulePortion].append(frame);
    // New updates always target the next 100ms slice. Bring forward a
    // timer that was sleeping through later, empty slices.
    if (!updatePusher->isActive() || updatePusher->interval() > 100) {
        updatePusher->start(100);
    }
}

bool Updater::updatesPending()
{
    for (int i = 0; i < 10; ++i)
        if (!frames[i].isEmpty()) {
            return true;
        }

    return false;
}

void Updater::destroyed(Image *frame)
{
    for (int i = 0; i < 10; ++i) {
        int pos = frames[i].indexOf(frame);
        if (pos != -1) {
            frames[i].remove(pos);
        }
    }

    if (!updatesPending()) {
        updatePusher->stop();
    }
}

void Updater::pushUpdates()
{
    // The one-shot timer may have skipped several empty slices. Advance
    // directly to the earliest slice that contains pending updates.
    int distance = 1;
    while (distance <= 10 &&
            frames[(timePortion + distance) % 10].isEmpty()) {
        ++distance;
    }
    if (distance > 10) {
        return;
    }
    timePortion = (timePortion + distance) % 10;

    // Notify all images for the given slice.
    QVector<Image *>::const_iterator iter;
    for (iter = frames[timePortion].constBegin();
            iter != frames[timePortion].constEnd(); ++iter) {
        (*iter)->notifyPerformUpdate();
    }

    //Dump the contents of the table, everything delivered
    frames[timePortion].clear();

    if (!updatesPending()) {
        updatePusher->stop();
        return;
    }

    // Skip empty 100ms slices instead of waking for each one.
    for (int distance = 1; distance <= 10; ++distance) {
        const int slot = (timePortion + distance) % 10;
        if (!frames[slot].isEmpty()) {
            updatePusher->start(distance * 100);
            return;
        }
    }
}

}

#include "moc_updater.cpp"
