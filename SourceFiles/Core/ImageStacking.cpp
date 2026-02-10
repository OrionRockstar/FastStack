#include "pch.h"
#include "ImageStacking.h"
#include "Drizzle.h"

ImageStacking::PixelRows::PixelRows(int num_imgs, int width) : m_width(width), m_num_imgs(num_imgs) {
    m_size = num_imgs * width;
    m_pixels = std::vector<float>(m_size);
}

void ImageStacking::PixelRows::fill(const ImageFilePtrVector& vec, const ImagePoint& start_point) {

    for (int i = 0; i < vec.size(); ++i) {
        switch (vec[i]->type()) {
        case ImageFile::Type::FITS:
            dynamic_cast<FITS*>(vec[i].get())->readRow_toFloat(&(*this)(0, i), start_point.y(), start_point.channel());
            break;
        }
    }
}

void ImageStacking::PixelRows::fillPixelStack(Pixelstack& pixelstack, int x, int ch) {

    if (pixelstack.size() != pixelstack.capacity())
        pixelstack.resize(pixelstack.capacity());

    for (int i = 0; i < pixelstack.size(); ++i)
        pixelstack[i] = (*this)(x, i);
}



float ImageStacking::mean(const Pixelstack& pixelstack) {

    float mean = 0;

    for (float pixel : pixelstack)
        mean += pixel;

    return mean / pixelstack.size();
}

float ImageStacking::standardDeviation(const Pixelstack& pixelstack) {

    float mean = 0;
    for (float pixel : pixelstack)
        mean += pixel;

    mean /= pixelstack.size();

    double d;
    double var = 0;
    for (float pixel : pixelstack) {
        d = pixel - mean;
        var += d * d;
    }

    return (float)sqrt(var / pixelstack.size());
}

float ImageStacking::median(Pixelstack& pixelstack) {

    std::nth_element(pixelstack.begin(), pixelstack.begin() + pixelstack.size() / 2, pixelstack.end());

    return pixelstack[pixelstack.size() / 2];
}

float ImageStacking::min(const Pixelstack& pixelstack) {

    float min = std::numeric_limits<float>::max();

    for (float pixel : pixelstack)
        if (pixel < min)
            min = pixel;

    return min;
}

float ImageStacking::max(const Pixelstack& pixelstack) {

    float max = std::numeric_limits<float>::min();

    for (float pixel : pixelstack)
        if (pixel > max)
            max = pixel;

    return max;
}


void ImageStacking::minMaxClipping(Pixelstack& pixelstack, int num_min, int num_max) {

    int mid = pixelstack.size() / 2;

    num_min = math::min(mid - 1, num_min);
    num_max = math::min(mid - 1, num_max);

    std::sort(pixelstack.begin(), pixelstack.end());

    //for (int i = 0; i < num_max; ++i)
        //pixelstack.pop_back();

    //for (int i = 0; i < pixelstack.size() - num_min; ++i)
        //pixelstack[i] = pixelstack[i + num_min];
    
    //for (int i = 0; i < num_min; ++i)
        //pixelstack.pop_back();

    pixelstack.erase(pixelstack.begin(), pixelstack.begin() + num_min);
    pixelstack.erase(pixelstack.end() - num_max, pixelstack.end());
}

void ImageStacking::percintileClipping(Pixelstack& pixelstack, float p_low, float p_high) {

    float med = median(pixelstack);

    if (med == 0)
        return;

    for (auto it = pixelstack.begin(); it != pixelstack.end();) {
        if ((med - *it) / med > p_low || (*it - med) / med > p_high)
            it = pixelstack.erase(it);
        else
            it++;
    }
}

void ImageStacking::sigmaClip(Pixelstack& pixelstack,float med, float sigma, float s_low, float s_high) {

    float l_limit = med - s_low * sigma;
    float u_limit = med + s_high * sigma;

    for (auto it = pixelstack.begin(); it != pixelstack.end(); ) {
        if (*it<l_limit || *it>u_limit)
            it = pixelstack.erase(it);
        else
            it++;
    }
}

void ImageStacking::sigmaClipping(Pixelstack& pixelstack, float s_low, float s_high) {

    std::sort(pixelstack.begin(), pixelstack.end());
    float old_stddev = 0;

    for (int iter = 0; iter < 5; ++iter) {
        float median = pixelstack[pixelstack.size() / 2];
        float stddev = standardDeviation(pixelstack);

        if (stddev == 0 || (old_stddev - stddev) == 0)  break;

        sigmaClip(pixelstack, median, stddev, s_low, s_high);
        /*float l_limit = median - s_low * stddev;
        float u_limit = median + s_high * stddev;

        for (auto it = pixelstack.begin(); it != pixelstack.end(); ) {
            if (*it<l_limit || *it>u_limit)
                it = pixelstack.erase(it);
            else
                it++;
        }*/
            
        old_stddev = stddev;
    }
}

void ImageStacking::winsorizedSigmaClipping(Pixelstack& pixelstack, float s_low, float s_high) {

    std::sort(pixelstack.begin(), pixelstack.end());

    for (int iter = 0; iter < 5; iter++) {

        float median = pixelstack[pixelstack.size() / 2];
        float stddev = standardDeviation(pixelstack);
        float old_stddev = 0;
        float m = median;
        do {
            float m0 = m - 1.5 * stddev;
            float m1 = m + 1.5 * stddev;

            for (auto& pixel : pixelstack) {
                if (pixel < m0)
                    pixel = m0;
                if (pixel > m1)
                    pixel = m1;
            }
            m = pixelstack[pixelstack.size() / 2]; //mean(pixelstack);
            old_stddev = stddev;
            stddev = 1.134 * standardDeviation(pixelstack);
        }
        while (abs(stddev - old_stddev) / old_stddev > 0.0005);

        if (stddev == 0 || (old_stddev - stddev) == 0)  break;

        sigmaClip(pixelstack, m, stddev, s_low, s_high);
        /*float l_limit = m - l_sigma * stddev;
        float u_limit = m + u_sigma * stddev;

        for (auto it = pixelstack.begin(); it != pixelstack.end(); ) {
            if (*it < l_limit || *it > u_limit)
                it = pixelstack.erase(it);
            else
                it++;
        }*/
    }
}

void ImageStacking::averagedSigmaClipping(Pixelstack& pixelstack, float s_low, float s_high) {

    std::sort(pixelstack.begin(), pixelstack.end());
    float m = pixelstack[pixelstack.size() / 2];
    float s = 0;
    for (auto p : pixelstack) {
        double d = p - m;
        s += (d * d / m);
    }
    s = sqrt(s / pixelstack.size());

    float old_stddev = 0;
    for (int iter = 0; iter < 5; ++iter) {
        m = pixelstack[pixelstack.size() / 2];
        float stddev = s * sqrtf(m);

        if (stddev == 0 || (old_stddev - stddev) == 0)  break;

        sigmaClip(pixelstack, m, stddev, s_low, s_high);
        /*float l_limit = m - l_sigma * stddev;
        float u_limit = m + u_sigma * stddev;

        for (auto it = pixelstack.begin(); it != pixelstack.end(); ) {
            if (*it<l_limit || *it>u_limit)
                it = pixelstack.erase(it);
            else
                it++;
        }*/
        old_stddev = stddev;
    }
}

void ImageStacking::linearFitClipping(Pixelstack& pixelstack, float s_low, float s_high) {

    std::sort(pixelstack.begin(), pixelstack.end());

    float old_sigma = 0;
    for (int iter = 0; iter < 5; ++iter) {

        Matrix points(pixelstack.size(), 2);
        Matrix pixs(pixelstack.size());

        for (int i = 0; i < pixelstack.size(); ++i) {
            points.setRow(i, { 1.0,double(i) });
            pixs[i] = pixelstack[i];
        }

        Matrix c = Matrix::leastSquares(points, pixs);
        double b = c[0];
        double a = c[1];

        float sigma = 0;
        for (int i = 0; i < pixelstack.size(); ++i)
            sigma += abs(pixelstack[i] - (a * i + b));

        sigma /= pixelstack.size();

        if (sigma == 0 || (old_sigma - sigma) == 0)  break;

        int i = 0;
        for (auto it = pixelstack.begin(); it != pixelstack.end(); ++i) {
            float v = a * i + b;
            if ((v - *it) / sigma > s_low || (*it - v) / sigma > s_high)
                it = pixelstack.erase(it);
            else
                it++;
        }
        old_sigma = sigma;
    }
}

void ImageStacking::rejectionNormalization(Pixelstack& pixelstack, int ch) {

    if (m_rejection == Rejection::none)
        return;

    using RN = RejectionNormalization;
    float m0 = m_lev[0][ch];
    switch (m_rej_norm) {
    case RN::scaling_zero_offset:
        for (int i = 1; i < pixelstack.size(); ++i)
            pixelstack[i] = m_sfv[i][ch] * (pixelstack[i] - m_lev[i][ch]) + m0;
        return;
    case RN::flux_equalization:
        for (int i = 1; i < pixelstack.size(); ++i)
            pixelstack[i] = pixelstack[i] * (m0 / m_lev[i][ch]);
        return;
    default:
        return;
    }

}

void ImageStacking::pixelRejection(Pixelstack& pixelstack) {
    using R = Rejection;

    switch (m_rejection) {

    case R::min_max:
        return minMaxClipping(pixelstack, m_minmax_low, m_minmax_high);

    case R::percintile:
        return percintileClipping(pixelstack, m_perc_low, m_perc_high);

    case R::sigma:
        return sigmaClipping(pixelstack, m_sigma_low, m_sigma_high);

    case R::winsorized_sigma:
        return winsorizedSigmaClipping(pixelstack, m_sigma_low, m_sigma_high);

    case R::averaged:
        return averagedSigmaClipping(pixelstack, m_sigma_low, m_sigma_high);

    case R::linear_fit:
        return linearFitClipping(pixelstack, m_liner_low, m_linear_high);

    default:
        return;
    }
}

//needs image numbers, to match with respect location estimators and scaling functions
void ImageStacking::outputNormalization(Pixelstack& pixelstack, int ch) {
    //assumes pixel stack is ordered by image number and ahs no missing values
    using ON = OutputNormalization;
    float m0 = m_lev[0][ch];
    switch (m_out_norm) {
    case ON::additive:
        for (int i = 1; i < pixelstack.size(); ++i)
            pixelstack[i] = pixelstack[i] - m_lev[i][ch] + m0;
        return;
    case ON::multiplicative:
        for (int i = 1; i < pixelstack.size(); ++i)
            pixelstack[i] = pixelstack[i] * (m0 / m_lev[i][ch]);
        return;

    case ON::additive_scaling:
        for (int i = 1; i < pixelstack.size(); ++i)
            pixelstack[i] = m_sfv[i][ch] * (pixelstack[i] - m_lev[i][ch]) + m0;
        return;

    case ON::multiplicative_scaling:
        for (int i = 1; i < pixelstack.size(); ++i)
            pixelstack[i] = m_sfv[i][ch] * pixelstack[i] * (m0 / m_lev[i][ch]);
        return;

    }
}

float ImageStacking::pixelIntegration(Pixelstack& pixelstack) {

    switch (m_integration) {
    case Integration::average:
        return mean(pixelstack);

    case Integration::median:
        return median(pixelstack);

    case Integration::min:
        return min(pixelstack);

    case Integration::max:
        return max(pixelstack);
    default:
        return 0.0f;
    }
}

ImageStacking::ImageFilePtrVector ImageStacking::openFiles(const FileVector& files) {

    ImageFilePtrVector vec;
    vec.reserve(files.size());

    for (int i = 0; i < files.size(); ++i) {
        if (FITS::isFITS(files[i]))
            vec.push_back(std::make_unique<FITS>(files[i]));
    }

    return vec;
}

void ImageStacking::computeScaleEstimators(const ImageFilePtrVector& ifpv) {

    //using enum Normalization;

    if (m_rej_norm == RejectionNormalization::none || ifpv.size() == 0)
        return;// m_ps->text("Normalization: none");

    m_ps->text("Computing Scale Estimators...");

    std::array<std::array<float, 3>,2> mse; //scale estimators

    m_lev.resize(ifpv.size());
    m_sfv.resize(ifpv.size(), { 1.0f,1.0f,1.0f });

    Image32 temp;

    for (int i = 0; i < ifpv.size(); ++i) {

        switch (ifpv[i]->type()) {
        case ImageFile::Type::FITS:
            dynamic_cast<FITS*>(ifpv[i].get())->readAny(temp);
            break;

        case ImageFile::Type::TIFF:
            dynamic_cast<FITS*>(ifpv[i].get())->readAny(temp);
            break;
        }

        //bool compute = (m_rej_norm == RejectionNormalization::scaling_zero_offset)
        int n = math::min(i, 1);
        for (int ch = 0; ch < math::min<int>(temp.channels(), 3); ++ch) {
            m_lev[i][ch] = temp.computeMedian(ch, true);
            if (i > 1) {
                mse[n][ch] = temp.computeBWMV(ch, m_lev[i][ch], true);
                m_sfv[i][ch] = mse[0][ch] / mse[n][ch];
            }
        }
    }

    //std::array<QString, 5> n = { "none", "additive", "multiplicative", "additive scaling","multiplicative_scaling" };

    //m_ps->text("Normalization: " + n[int(m_normalization)]);
}

bool ImageStacking::isSameShapeImages(const FileVector& files) {

    int r_rows = 0, r_cols = 0, r_channels = 1;

    std::unique_ptr<ImageFile> imgf;
    bool ref = true;
    for (int i = 0; i < files.size(); ++i) {

        if (FITS::isFITS(files[i]))
            imgf = std::make_unique<FITS>(files[i]);

        if (imgf) {
            if (ref) {
                r_rows = imgf->rows();
                r_cols = imgf->cols();
                r_channels = imgf->channels();
                ref = false;
            }

            else {
                if (r_rows != imgf->rows())
                    return false;
                if (r_cols != imgf->cols())
                    return false;
                if (r_channels != imgf->channels())
                    return false;
            }
        }
    }

    return true;
}

Status ImageStacking::stackImages(const FileVector& light_paths, const FileVector& alignment_paths, Image32& output) {

    if (light_paths.size() < 2)
        return { false, "Must have at least two frames to stack." };
    
    if (!isSameShapeImages(light_paths))
        return { false, "Frames must be of same dimensions." };

    auto ifpv = openFiles(light_paths);
    if (ifpv.size() < 2)
        return { false, "Must have at least two frames of compatible file type to stack." };

    if (alignment_paths.empty())
        computeScaleEstimators(ifpv);
    else {
        m_ps->text("Fetching Scale Estimators...");
        std::array<float, 3> le;
        std::array<float, 3> rse = { 1,1,1 };
        AlignmentFile::estimatorReader(alignment_paths[0], le, rse);
        m_lev.push_back(le);
        m_sfv.push_back({ 1,1,1 });        

        for (int i = 1; i < alignment_paths.size(); ++i) {
            std::array<float, 3> se = { 1,1,1 };
            AlignmentFile::estimatorReader(alignment_paths[i], le, se);
            m_lev.push_back(le);
            m_sfv.push_back({ rse[0] / se[0], rse[1] / se[1], rse[2] / se[2]});
        }
    }

    output = Image32(ifpv[0]->rows(), ifpv[0]->cols(), ifpv[0]->channels());

    PixelRows pixel_rows(ifpv.size(), output.cols());
    Pixelstack pixelstack(pixel_rows.count());

    m_ps->text("Stacking " + QString::number(ifpv.size()) + " Images...");

    auto tp = getTimePoint();

    for (uint32_t ch = 0; ch < output.channels(); ++ch) {
        for (int y = 0; y < output.rows(); ++y) {

            //reads files
            pixel_rows.fill(ifpv, { 0, y, ch });

#pragma omp parallel for firstprivate(pixelstack)
            for (int x = 0; x < output.cols(); ++x) {

                pixel_rows.fillPixelStack(pixelstack, x, ch);

                rejectionNormalization(pixelstack, ch);
                pixelRejection(pixelstack);

                output(x,y,ch) = pixelIntegration(pixelstack);
            }
            m_ps->progress(((ch + 1) * (y + 1) * 100) / (output.channels() * output.rows()));      
        }
    }
    displayTimeDuration(tp);

    if (m_rej_norm != RejectionNormalization::none)
        output.normalize();

    m_sfv.clear();
    m_lev.clear();

    return { true, "" };
}





void ImageStackingWeightMap::PixelRows_t::fillPixelStack(Pixelstack_t& pixelstack, int x, int ch) {

    if (pixelstack.size() != pixelstack.capacity())
        pixelstack.resize(pixelstack.capacity());

    Pixelstack ps(pixelstack.size());

    PixelRows::fillPixelStack(ps, x, ch);

    for (int i = 0; i < ps.size(); ++i) {
        pixelstack[i].value = ps[i];
        pixelstack[i].img_num = i;
    }
}


float ImageStackingWeightMap::mean(const Pixelstack_t& pixelstack) {

    float mean = 0;

    for (const Pixel_t& pixel : pixelstack)
        mean += pixel.value;

    return mean / pixelstack.size();
}

float ImageStackingWeightMap::standardDeviation(const Pixelstack_t& pixelstack) {

    float mean = 0;
    for (const Pixel_t& pixel : pixelstack)
        mean += pixel.value;

    mean /= pixelstack.size();

    double d;
    double var = 0;
    for (const Pixel_t& pixel : pixelstack) {
        d = pixel.value - mean;
        var += d * d;
    }

    return sqrtf(var / pixelstack.size());
}

float ImageStackingWeightMap::median(Pixelstack_t& pixelstack) {
    std::nth_element(pixelstack.begin(), pixelstack.begin() + pixelstack.size() / 2, pixelstack.end(), Pixel_t());

    return pixelstack[pixelstack.size() / 2].value;
}

float ImageStackingWeightMap::min(const Pixelstack_t& pixelstack) {

    float min = std::numeric_limits<float>::max();

    for (Pixel_t pixel : pixelstack)
        if (pixel.value < min)
            min = pixel.value;

    return min;
}

float ImageStackingWeightMap::max(const Pixelstack_t& pixelstack) {

    float max = std::numeric_limits<float>::min();

    for (Pixel_t pixel : pixelstack)
        if (pixel.value > max)
            max = pixel.value;

    return max;
}


void ImageStackingWeightMap::sigmaClip(const ImagePoint& point, Pixelstack_t& pixelstack, float l_sigma, float u_sigma) {

    std::sort(pixelstack.begin(), pixelstack.end(), Pixel_t());
    float old_stddev = 0;

    for (int iter = 0; iter < 5; ++iter) {
        float median = pixelstack[pixelstack.size() / 2].value;
        float stddev = standardDeviation(pixelstack);

        if (stddev == 0 || (old_stddev - stddev) == 0)  break;

        float l_limit = median - l_sigma * stddev;
        float u_limit = median + u_sigma * stddev;

        for (auto it = pixelstack.begin(); it != pixelstack.end();) {
            if (it->value < l_limit || u_limit < it->value)
                it = pixelstack.erase(it);
            else
                it++;
        }

        old_stddev = stddev;
    }

    for (auto pixel : pixelstack)
        m_weight_maps[pixel.img_num](point) = 255;
}

void ImageStackingWeightMap::winsorizedSigmaClip(const ImagePoint& point, Pixelstack_t& pixelstack, float l_sigma, float u_sigma) {

    Pixelstack_t copy(pixelstack);

    std::sort(pixelstack.begin(), pixelstack.end(), Pixel_t());

    for (int iter = 0; iter < 3; iter++) {

        float median = pixelstack[pixelstack.size() / 2].value;
        float stddev = standardDeviation(pixelstack);
        float old_stddev = 0;
        float m = median;
        do {
            float m0 = m - 1.5 * stddev;
            float m1 = m + 1.5 * stddev;

            for (auto& pixel : pixelstack) {
                if (pixel.value < m0)
                    pixel.value = m0;
                else if (pixel.value > m1)
                    pixel.value = m1;
            }
            m = pixelstack[pixelstack.size() / 2].value; //mean(pixelstack);
            old_stddev = stddev;
            stddev = 1.134 * standardDeviation(pixelstack);
        } while (abs(stddev - old_stddev) / old_stddev > 0.0005);

        float l_limit = median - l_sigma * stddev;
        float u_limit = median + u_sigma * stddev;

        for (auto it = pixelstack.begin(); it != pixelstack.end(); ) {
            if (it->value < l_limit || it->value > u_limit)
                it = pixelstack.erase(it);
            else
                it++;
        }
    }


    //std::sort(pixelstack.begin(), pixelstack.end(), [](const Pixel_t& a, const Pixel_t& b) { return (a.img_num < b.img_num); });
    //for (auto pixel : pixelstack)
        //m_weight_maps[pixel.img_num](point) = 255;

    for (auto p : pixelstack) {
        if (p.value - copy[p.img_num].value != 0.0f)
            m_weight_maps[p.img_num](point) = 255 * (1 - (abs(p.value - copy[p.img_num].value) / math::max(p.value, copy[p.img_num].value)));
        else
            m_weight_maps[p.img_num](point) = 255;
    }
}


void ImageStackingWeightMap::pixelRejection(const ImagePoint& point, Pixelstack_t& pixelstack) {

    using R = Rejection;

    switch (m_rejection) {

    case R::sigma:
        return sigmaClip(point, pixelstack, m_sigma_low, m_sigma_high);

    case R::winsorized_sigma:
        return winsorizedSigmaClip(point, pixelstack, m_sigma_low, m_sigma_high);

    //case percintile_clip:
        //return percintileClipping(point, pixelstack, 0.1f, 0.9f);

    default:
        return;
    }
}

void ImageStackingWeightMap::outputNormalization(Pixelstack_t& pixelstack, int ch) {

    using ON = OutputNormalization;
    float m0 = m_lev[0][ch];
    switch (m_out_norm) {
    case ON::additive:
        for (auto& p : pixelstack)
            p.value = p.value - m_lev[p.img_num][ch] + m0;
        return;
    case ON::multiplicative:
        //for (int i = 1; i < pixelstack.size(); ++i)
            //pixelstack[i] = pixelstack[i] * (m0 / m_lev[i][ch]);
        return;

    case ON::additive_scaling:
        //for (int i = 1; i < pixelstack.size(); ++i)
            //pixelstack[i] = m_sfv[i][ch] * (pixelstack[i] - m_lev[i][ch]) + m0;
        return;

    case ON::multiplicative_scaling:
        //for (int i = 1; i < pixelstack.size(); ++i)
            //pixelstack[i] = m_sfv[i][ch] * pixelstack[i] * (m0 / m_lev[i][ch]);
        return;

    }
}

float ImageStackingWeightMap::pixelIntegration(Pixelstack_t& pixelstack) {

    switch (m_integration) {
    case Integration::average:
        return mean(pixelstack);

    case Integration::median:
        return median(pixelstack);

    case Integration::min:
        return min(pixelstack);

    case Integration::max:
        return max(pixelstack);
    default:
        return 0.0f;
    }
}

void ImageStackingWeightMap::writeWeightMaps(std::filesystem::path parent_directory, const FileVector& files) {

    parent_directory /= "WeightMaps";

    if (std::filesystem::exists(parent_directory))
        std::filesystem::remove_all(parent_directory);

    std::filesystem::create_directory(parent_directory);


    //don't need weight maps as member
    //pass as arg
    for (int i = 0; i < m_weight_maps.size(); ++i) {
        auto path = parent_directory.string();// +"//" + m_file_paths[i].stem().string();

        if (path.substr(path.length() - 5) == "_temp")
            path = path.substr(0, path.length() - 5);

        WeightMapImage wmi;
        wmi.create(path);
        wmi.write(m_weight_maps[i]);
    }

    m_weight_maps.clear();
}

//not really correct rejecting too many pixels?!
Status ImageStackingWeightMap::stackImages(const FileVector& paths, Image32& output, std::filesystem::path parent_directory) {

    //if (m_rejection == Rejection::none)
        //return ImageStacking::stackImages(paths, output);

    if (paths.size() < 2)
        return { false, "Must have at least two frames to stack." };

    if (!isSameShapeImages(paths))
        return { false, "Frames must be of same dimensions." };

    auto ifpv = openFiles(paths);
    if (ifpv.size() < 2)
        return { false, "Must have at least two frames of compatible file type to stack." };

    computeScaleEstimators(ifpv);

    output = Image32(ifpv[0]->rows(), ifpv[0]->cols(), ifpv[0]->channels());

    m_weight_maps.resize(ifpv.size());
    for (auto& wm : m_weight_maps)
        wm = Image8(output.rows(), output.cols(), output.channels());

    PixelRows_t pixel_rows(ifpv.size(), output.cols());
    Pixelstack_t pixelstack(ifpv.size());

    m_ps->text("Stacking " + QString::number(ifpv.size()) + " Images & Generate Weight Maps...");

    for (uint32_t ch = 0; ch < output.channels(); ++ch) {

        for (int y = 0; y < output.rows(); ++y) {

            pixel_rows.fill(ifpv, { 0, y, ch });

#pragma omp parallel for firstprivate(pixelstack)
            for (int x = 0; x < output.cols(); ++x) {

                pixel_rows.fillPixelStack(pixelstack, x, ch);

                //uses m_weight_map
                pixelRejection({ x,y,ch }, pixelstack);

                output(x, y, ch) = pixelIntegration(pixelstack);

            }
            m_ps->progress(((ch + 1) * (y + 1) * 100) / (output.channels() * output.rows()));
        }
    }
    
    writeWeightMaps(parent_directory, paths);

    //if (m_normalization != Normalization::none)
        //output.normalize();

    return { true, "" };
}