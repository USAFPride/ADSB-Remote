#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#ifndef ADSBIN_MAX_POSITION_RANGE_NM
#define ADSBIN_MAX_POSITION_RANGE_NM 500.0
#endif
#define ADSBIN_LOCAL_CPR_RANGE_NM 180.0
#define ADSBIN_POSITION_SPEED_KT 1200.0
#define ADSBIN_POSITION_JITTER_NM 2.0

static inline bool adsbin_position_coordinates_valid(double lat,double lon)
{
    return isfinite(lat)&&isfinite(lon)&&lat>=-90.0&&lat<=90.0&&
           lon>=-180.0&&lon<=180.0&&(lat!=0.0||lon!=0.0);
}
/* Haversine with clamped radicand; handles antimeridian and poles. */
static inline double adsbin_position_distance_nm(double lat1,double lon1,double lat2,double lon2)
{
    const double rad=0.017453292519943295;
    double a=sin((lat2-lat1)*rad*0.5),b=sin((lon2-lon1)*rad*0.5);
    double q=a*a+cos(lat1*rad)*cos(lat2*rad)*b*b;
    q=q<0.0?0.0:q>1.0?1.0:q;
    return 6875.4935415698784*atan2(sqrt(q),sqrt(1.0-q));
}
static inline bool adsbin_position_in_range(double lat,double lon,double ref_lat,double ref_lon,double limit)
{
    return adsbin_position_coordinates_valid(lat,lon)&&
           isfinite(ref_lat)&&isfinite(ref_lon)&&ref_lat>=-90.0&&ref_lat<=90.0&&
           ref_lon>=-180.0&&ref_lon<=180.0&&
           adsbin_position_distance_nm(lat,lon,ref_lat,ref_lon)<=limit;
}
static inline bool adsbin_position_motion_valid(double lat,double lon,int64_t now,
    double old_lat,double old_lon,int64_t old_us)
{
    if(now<old_us||old_us<0)return false;
    double limit=ADSBIN_POSITION_JITTER_NM+ADSBIN_POSITION_SPEED_KT*((double)(now-old_us)/3600000000.0);
    return adsbin_position_distance_nm(lat,lon,old_lat,old_lon)<=limit;
}
