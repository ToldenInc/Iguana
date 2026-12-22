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

#include "animtimer.h"
#include "animprovider.h"

#include <QTimer>
#include <climits>
#include <QVector>

namespace khtmlImLoad
{

AnimTimer::AnimTimer()
{
    animTicks = new QTimer(this);
    animTicks->setSingleShot(true);
    connect(animTicks, SIGNAL(timeout()),
            this,      SLOT(tick()));
}

void AnimTimer::nextFrameIn(AnimProvider *provider, int ms)
{
    if (pending.contains(provider)) {
        return;
    }

    pending[provider] = ms;

    if (!animTicks->isActive()) {
        lastTime = QTime::currentTime();
        animTicks->start(qMax(1, ms));
    } else if (ms < animTicks->remainingTime()) {
        // Wake for an earlier frame without polling every 10 ms.
        animTicks->start(qMax(1, ms));
    }
}

void AnimTimer::tick()
{
    QTime newTime = QTime::currentTime();
    int   change  = lastTime.msecsTo(newTime);
    lastTime      = newTime;
    if (change < 1) {
        change = 1;    //Just in case someone changes the clock or something
    }

    QVector<AnimProvider *> toHandle;

    for (QMap<AnimProvider *, int>::iterator iter = pending.begin();
            iter != pending.end(); ++iter) {
        iter.value() -= change;
        if (iter.value() <= 0) {
            toHandle.append(iter.key());
        }
    }

    //Notify all images for the given slice.
    QVector<AnimProvider *>::const_iterator iter;
    for (iter  = toHandle.constBegin();
            iter != toHandle.constEnd(); ++iter) {
        pending.remove(*iter);
        (*iter)->switchFrame();
    }

    if (pending.isEmpty()) {
        animTicks->stop();
        return;
    }

    // Sleep until the next frame is due. A periodic 10 ms timer wakes the
    // event loop even when no animation needs attention, wasting CPU power.
    int nextDelay = INT_MAX;
    for (QMap<AnimProvider *, int>::const_iterator iter = pending.constBegin();
            iter != pending.constEnd(); ++iter) {
        nextDelay = qMin(nextDelay, iter.value());
    }
    animTicks->start(qMax(1, nextDelay));
}

void AnimTimer::destroyed(AnimProvider *provider)
{
    pending.remove(provider);

    // Do not keep the shared timer alive when its last animation is stopped
    // or destroyed. This avoids a needless event-loop wakeup.
    if (pending.isEmpty()) {
        animTicks->stop();
    }
}

}

#include "moc_animtimer.cpp"
