// The contact report and the contact pairs
#include "game/physics/cPhysHandle.h"
#include "game/collision_box_calls.h"
#include "game/vec_ops.h"
#include "game/scalar_ops.h"
#include "MSL/cmath"
#include "game/physics/physHandleCalls.h"

u32 sAgeiaContactReportAllocSize;

// class operator new: from the physics allocator
void* cAgeiaContactReport::operator new(u32 size) {
    sAgeiaContactReportAllocSize = size;
    return physicsAlloc(size);
}

extern "C" void physDispatchContact(sShapeRef* a, sShapeRef* b, cPhysHandle* c, cPhysHandle* d, const sVector4* v) {
    sContactPair rec;
    rec.mFlags[0] = 0;
    rec.mFlags[1] = 0;
    rec.mFlags[2] = 0;
    rec.mFlags[3] = 0;
    rec.mFlags[4] = 0;
    rec.mpFirst = 0;
    rec.mpSecond = 0;
    rec.mpItem = 0;
    rec.mpC = 0;
    rec.mpD = 0;
    physClassifyShapePair(a, b, c, d, &rec);
    physLinkNodePair((sLinkNode*)a, (sLinkNode*)b);
    physGiveContactVector(&rec, *v);
}

// Reader of the stream cAgeiaContactReport::onContactNotify gets: a count of groups; each group has two actors, a flag half and a count
// of points; each point has a vector and a count of samples; each sample has a value and words chosen by the group's flags.
// The PhysX SDK's NxContactStreamIterator as its public header has it (pairs / patches / points).
struct sStreamReader {
    sStreamReader(const u32* stream) {
        mpCursor = stream;
        mGroupsLeft = mTotal = mpCursor ? *mpCursor++ : 0;
    }

    int nextGroup() {
        while (mGroupsLeft-- != 0) {
            u32 bin0 = *mpCursor++;
            u32 bin1 = *mpCursor++;
            mpActorA = (cEngineShape*)bin0;
            mpActorB = (cEngineShape*)bin1;
            u32 t = *mpCursor++;
            mPointsLeft = mCount = t & 0xFFFF;
            mFlags = t >> 16;
            return 1;
        }
        return 0;
    }

    int nextPoint() {
        if (mPointsLeft-- != 0) {
            mpPoint = (const sVector3*)mpCursor;
            mpCursor += 3;
            mSamplesLeft = mSamples = *mpCursor++;
            return 1;
        }
        return 0;
    }

    int nextSample() {
        if (mSamplesLeft-- != 0) {
            mpSample = mpCursor;
            mpCursor += 3;
            u32 binary = *mpCursor++;
            u32 wide = binary & 0x80000000;
            binary |= 0x80000000;
            mValue = (f32&)binary;
            if (mFlags & 1) {
                mIndexC = *mpCursor++;
            } else {
                mIndexC = 0xFFFFFFFF;
            }
            if (mFlags & 0x80) {
                mpExtra = mpCursor++;
            } else {
                mpExtra = 0;
            }
            if (mFlags & 4) {
                if (wide) {
                    mIndexA = *mpCursor++;
                    mIndexB = *mpCursor++;
                } else {
                    mIndexA = *mpCursor++;
                    mIndexB = mIndexA >> 16;
                    mIndexA &= 0xFFFF;
                }
            } else {
                mIndexA = 0xFFFFFFFF;
                mIndexB = 0xFFFFFFFF;
            }
            return 1;
        }
        return 0;
    }

  u32 mTotal;
  cEngineShape* mpActorA;      // the pair's shapes (NxContactStreamIterator's getShape)
  cEngineShape* mpActorB;
  u16 mFlags;
  u16 mCount;
  const sVector3* mpPoint;
  u32 mSamples;
  const u32* mpSample;
  f32 mValue;
  u32 mIndexA;
  u32 mIndexB;
  u32 mIndexC;
  u32 mGroupsLeft;
  u32 mPointsLeft;
  u32 mSamplesLeft;
  const u32* mpExtra;
  const u32* mpCursor;
};

// hands each group of the stream to physDispatchContact with the sum of its point vectors
void cAgeiaContactReport::onContactNotify(sStreamArgs* args) {
    cAgeiaActorInterface* actorA = args->mpActorA;
    cAgeiaActorInterface* actorB = args->mpActorB;
    actorA->getGroup();
    actorB->getGroup();
    cPhysHandle* handleA = (cPhysHandle*)actorA->getUserData();
    cPhysHandle* handleB = (cPhysHandle*)actorB->getUserData();
    sStreamReader reader(args->mpStream);
    while (reader.nextGroup()) {
        sShapeRef* shapeA = (sShapeRef*)reader.mpActorA->getUserData();
        sShapeRef* shapeB = (sShapeRef*)reader.mpActorB->getUserData();
        sVector3 sum;
        set3(sum, 0.0f, 0.0f, 0.0f);
        while (reader.nextPoint()) {
            sum.x = sum.x + reader.mpPoint->x;
            sum.y = sum.y + reader.mpPoint->y;
            sum.z = sum.z + reader.mpPoint->z;
            while (reader.nextSample()) {
            }
        }
        sVector4 force(sum.x, sum.y, sum.z, 0.0f);
        physDispatchContact(shapeA, shapeB, handleA, handleB, &force);
    }
}

sBodyTracker::sBodyTracker() {
    mpBody = 0;
    bodyTrackerClearVectors(this);
}

extern "C" void bodyTrackerSetBody(sBodyTracker* self, cEngineBody* body) {
    self->mpBody = body;
}

extern "C" void bodyTrackerStep(sBodyTracker* self, f32 step) {
    if (self->mpBody) {
        sVector4 pos;
        self->mpBody->getLinearVelocityVec4(&pos);
        f32 inverse = 1.0f / step;
        sVector4 diff = psSub3(pos, self->mVecA);
        psCopyVec4(&self->mVecB, &diff);
        psCopyVec4(&self->mVecA, &pos);
        psScaleVec4InPlace(&self->mVecB, inverse);
    }
}

extern "C" void bodyTrackerClearVectors(sBodyTracker* self) {
    sVector4 a(0.0f, 0.0f, 0.0f, 0.0f);
    sVector4 b(0.0f, 0.0f, 0.0f, 0.0f);
    psCopyVec4(&self->mVecB, &a);
    psCopyVec4(&self->mVecA, &b);
}

extern "C" void physClassifyShapePair(sShapeRef* a, sShapeRef* b, cPhysHandle* c, cPhysHandle* d, sContactPair* rec) {
    if (a && b) {
        if (a->mKind == 5 && (u32)(b->mKind - 1) <= 1) {
            rec->mpFirst = a;
            rec->mFlags[0] = 1;
            rec->mpItem = a->mpItem;
            rec->mpSecond = b;
            rec->mpC = c;
        } else if (b->mKind == 5 && (u32)(a->mKind - 1) <= 1) {
            rec->mpFirst = b;
            rec->mFlags[0] = 1;
            rec->mpItem = b->mpItem;
            rec->mpSecond = a;
            rec->mpD = d;
        } else if (b->mKind == 1 || b->mKind == 2 || (u32)(a->mKind - 1) <= 1) {
            if (a->mKind == 6 || a->mKind == 4) {
                rec->mpC = c;
            } else if (b->mKind == 6 || b->mKind == 4) {
                rec->mpD = d;
            }
            if (a->mKind == 4 || b->mKind == 4) {
                rec->mFlags[2] = 1;
            } else {
                rec->mFlags[1] = 1;
            }
        } else if (a->mKind == 3 || b->mKind == 3) {
            if (a->mKind == 5 || b->mKind == 5) {
                if (a->mKind == 5 && c) {
                    rec->mpC = c;
                    if (c) {
                        c->mbTerrainContact = 1;
                    }
                }
                if (b->mKind == 5 && d) {
                    rec->mpD = d;
                    if (d) {
                        d->mbTerrainContact = 1;
                    }
                }
                rec->mFlags[3] = 1;
            } else {
                if ((a->mKind == 6 || a->mKind == 4) && c) {
                    rec->mpC = c;
                    if (c) {
                        c->mbTerrainContact = 1;
                    }
                }
                if ((b->mKind == 6 || b->mKind == 4) && d) {
                    rec->mpD = d;
                    if (d) {
                        d->mbTerrainContact = 1;
                    }
                }
                rec->mFlags[4] = 1;
            }
        } else {
            if (c) {
                rec->mpC = c;
            } else {
                rec->mpItem = a->mpItem;
            }
            if (d) {
                rec->mpD = d;
            } else {
                rec->mpItem = b->mpItem;
            }
            if (a->mKind == 6 || a->mKind == 4) {
                if (rec->mpC) {
                    rec->mpC->mbObjectContact = 1;
                }
            }
            if (b->mKind == 6 || b->mKind == 4) {
                if (rec->mpD) {
                    rec->mpD->mbObjectContact = 1;
                }
            }
        }
    }
    if (rec->mpItem) {
        rec->mpItem->setContact(1);
    }
}

// v = -v with w kept
inline void negateVec(sVector4* v, sVector4& negated) {
    psNeg3(&negated, *v);
    psCopyVec4(v, &negated);
}

// The contact's vector turned round for the other side.
static inline void reverseContact(sVector4* vector, sVector4& negated) {
    negateVec(vector, negated);
}

extern "C" void physGiveContactVector(sContactPair* rec, sVector4 vector) {
    if (rec->mFlags[1]) {
        if (rec->mpC) {
            physKeepContact(rec->mpC, 0, &vector, 1);
        } else if (rec->mpD) {
            sVector4 negated;
            reverseContact(&vector, negated);
            physKeepContact(rec->mpD, 0, &vector, 1);
        }
    } else if (rec->mFlags[2]) {
        if (rec->mpC) {
            physKeepContact(rec->mpC, 0, &vector, 1);
            ((cPlainPhysHandle*)rec->mpC)->mbGroundContact = 1;
        } else if (rec->mpD) {
            sVector4 negated;
            reverseContact(&vector, negated);
            physKeepContact(rec->mpD, 0, &vector, 1);
            ((cPlainPhysHandle*)rec->mpD)->mbGroundContact = 1;
        }
    } else if (rec->mFlags[3]) {
        if (rec->mpC) {
            physKeepContact(rec->mpC, 0, &vector, 2);
        } else if (rec->mpD) {
            sVector4 negated;
            reverseContact(&vector, negated);
            physKeepContact(rec->mpD, 0, &vector, 2);
        }
    } else if (rec->mFlags[4]) {
        if (rec->mpC) {
            physKeepContact(rec->mpC, 0, &vector, 3);
        } else if (rec->mpD) {
            sVector4 negated;
            reverseContact(&vector, negated);
            physKeepContact(rec->mpD, 0, &vector, 3);
        }
    } else if (rec->mFlags[0] == 0) {
        if (rec->mpC && rec->mpD) {
            physKeepContact(rec->mpC, rec->mpD, &vector, 5);
            sVector4 negated;
            reverseContact(&vector, negated);
            physKeepContact(rec->mpD, rec->mpC, &vector, 5);
        }
    }
}

extern "C" void physLinkNodePair(sLinkNode* a, sLinkNode* b) {
    sPhysicsScene* scene = getScene();
    if (a) {
        f32 stamp = scene->mStepStamp;
        if (a->mStamp == stamp && a->mpBest) {
            if (b->mKey > a->mpBest->mKey) {
                a->mpBest = b;
            }
        } else {
            a->mStamp = scene->mStepStamp;
            a->mpBest = b;
        }
    }
    if (b) {
        f32 stamp = scene->mStepStamp;
        if (b->mStamp == stamp) {
            if (a->mKey > a->mpBest->mKey) {
                b->mpBest = a;
            }
        } else {
            b->mStamp = scene->mStepStamp;
            b->mpBest = a;
        }
    }
}
