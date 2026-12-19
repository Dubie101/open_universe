# Local survey drop-in files

Place optional local files here. The survey uses them when present. Missing files keep the labeled procedural fallback.

Supported names:

- `elevation.asc`, `elevation.csv`, `elevation.tif`, `elevation.tiff`
- `satellite.asc`, `satellite.csv`, `satellite.tif`, `satellite.tiff`
- `soil.csv` with columns `youngs_pa,poisson,bulk_density_kg_m3,moisture`
- `weather.csv` with columns `temperature_k,pressure_pa` and optional `density_kg_m3,wind_mps,label`

Decoded formats: ESRI ASCII Grid, simple CSV rasters, uncompressed single-band TIFF/GeoTIFF, soil CSV, weather CSV.

Not decoded here: GDAL reprojection, compressed GeoTIFF, NetCDF, GRIB2, HDF5, BAG, ENVI cubes.

These files are local samples, not a validated sensor product, not laboratory cores, not a certified weather product, and not a physical experiment.

The same names are also read from `Saved/SurveyIngest/`.
