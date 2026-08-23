#include "pch.h"
#include "ImageStacking.h"
#include "Drizzle.h"
#include "BitImage.h"
#include "Bitmap.h"

bool ImageStacking::areImagesSameShape(const ISFVector& files) {

    int r_rows = 0, r_cols = 0, r_channels = 1;

    std::unique_ptr<ImageFile> imgf;
    bool ref = true;
    for (int i = 0; i < files.size(); ++i) {

        if (FITS::isFITS(files[i].light))
            imgf = std::make_unique<FITS>(files[i].light);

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

ImageStacking::IFPVector ImageStacking::openFiles(const ISFVector& files) {

    IFPVector vec;
    vec.reserve(files.size());

    for (int i = 0; i < files.size(); ++i) {
        if (FITS::isFITS(files[i].light))
            vec.push_back(std::make_unique<FITS>(files[i].light));
    }

    return vec;
}


void ImageStacking::computeScaleEstimators(const IFPVector& ifpv) {

    //if (m_rej_norm == RejectionNormalization::none || ifpv.size() == 0)
        //return;// m_ps->text("Normalization: none");

    //ps->text("Computing Scale Estimators...");

    std::array<std::array<float, 3>, 2> mse; //scale estimators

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
    //ps->text("Normalization: " + n[int(m_normalization)]);
}

void ImageStacking::fetchScaleEstimators(const ISFVector& files) {

    std::array<float, 3> le;
    std::array<float, 3> rse = { 1,1,1 };
    AlignmentFile::estimatorReader(files[0].alignment, le, rse);
    m_lev.push_back(le);
    m_sfv.push_back({ 1,1,1 });

    for (int i = 1; i < files.size(); ++i) {
        std::array<float, 3> se = { 1,1,1 };
        AlignmentFile::estimatorReader(files[i].alignment, le, se);
        m_lev.push_back(le);
        m_sfv.push_back({ rse[0] / se[0], rse[1] / se[1], rse[2] / se[2] });
    }
}




ImageStacking::PixelRows::PixelRows(int num_imgs, int width) : m_width(width), m_num_imgs(num_imgs) {
    m_size = num_imgs * width;
    m_pixels = std::vector<float>(m_size);
}

void ImageStacking::PixelRows::fill(const IFPVector& vec, int y, int ch) {

    std::mutex mutex;
    mutex.lock();
    for (int i = 0; i < vec.size(); ++i) {
        switch (vec[i]->type()) {
        case ImageFile::Type::FITS:
            dynamic_cast<FITS*>(vec[i].get())->readRow_toFloat(&(*this)(0, i), y, ch);
            break;
        }
    }
    mutex.unlock();
}

void ImageStacking::PixelRows::fillPixelStack(Pixelstack& pixelstack, int x, int ch)const {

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


void ImageStacking::minMaxClipping(Pixelstack& pixelstack)const {

    int mid = pixelstack.size() / 2;

    int num_min = math::min(mid - 1, minMaxLow());
    int num_max = math::min(mid - 1, minMaxHigh());

    std::sort(pixelstack.begin(), pixelstack.end());

    pixelstack.erase(pixelstack.begin(), pixelstack.begin() + num_min);
    pixelstack.erase(pixelstack.end() - num_max, pixelstack.end());
}

void ImageStacking::percintileClipping(Pixelstack& pixelstack)const {

    float med = median(pixelstack);

    if (med == 0)
        return;

    for (auto it = pixelstack.begin(); it != pixelstack.end();) {
        if ((med - *it) / med > percentileLow() || (*it - med) / med > percentileHigh())
            it = pixelstack.erase(it);
        else
            it++;
    }
}

void ImageStacking::sigmaClip(Pixelstack& pixelstack,float med, float sigma)const {

    float l_limit = med - sigmaLow() * sigma;
    float u_limit = med + sigmaHigh() * sigma;

    for (auto it = pixelstack.begin(); it != pixelstack.end(); ) {
        if (*it<l_limit || *it>u_limit)
            it = pixelstack.erase(it);
        else
            it++;
    }
}

void ImageStacking::sigmaClipping(Pixelstack& pixelstack)const {

    std::sort(pixelstack.begin(), pixelstack.end());
    float old_stddev = 0;

    for (int iter = 0; iter < 5; ++iter) {
        float median = pixelstack[pixelstack.size() / 2];
        float stddev = standardDeviation(pixelstack);

        if (stddev == 0 || (old_stddev - stddev) == 0)  break;

        sigmaClip(pixelstack, median, stddev);
            
        old_stddev = stddev;
    }
}

void ImageStacking::winsorizedSigmaClipping(Pixelstack& pixelstack)const {

    std::sort(pixelstack.begin(), pixelstack.end());

    for (int iter = 0; iter < 5; iter++) {

        float median = pixelstack[pixelstack.size() / 2];
        float stddev = standardDeviation(pixelstack);
        Pixelstack pixelstack_copy = pixelstack;

        float old_stddev = 0;
        float m = median;
        do {
            float m0 = m - 1.5 * stddev;
            float m1 = m + 1.5 * stddev;

            for (auto& pixel : pixelstack_copy) {
                if (pixel < m0)
                    pixel = m0;
                if (pixel > m1)
                    pixel = m1;
            }

            m = pixelstack_copy[pixelstack_copy.size() / 2];
            old_stddev = stddev;
            stddev = 1.134 * standardDeviation(pixelstack_copy);
        }
        while (abs(stddev - old_stddev) / old_stddev > 0.0005);

        if (stddev == 0 || (old_stddev - stddev) == 0)  break;

        sigmaClip(pixelstack, m, stddev);
    }
}

void ImageStacking::averagedSigmaClipping(Pixelstack& pixelstack)const {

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

        sigmaClip(pixelstack, m, stddev);

        old_stddev = stddev;
    }
}

void ImageStacking::linearFitClipping(Pixelstack& pixelstack)const {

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
            if ((v - *it) / sigma > linearFitLow() || (*it - v) / sigma > linearFitHigh())
                it = pixelstack.erase(it);
            else
                it++;
        }
        old_sigma = sigma;
    }
}

void ImageStacking::applyRejectionNormalization(Pixelstack& pixelstack, int ch) {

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
        return minMaxClipping(pixelstack);

    case R::percintile:
        return percintileClipping(pixelstack);

    case R::sigma:
        return sigmaClipping(pixelstack);

    case R::winsorized_sigma:
        return winsorizedSigmaClipping(pixelstack);

    case R::averaged:
        return averagedSigmaClipping(pixelstack);

    case R::linear_fit:
        return linearFitClipping(pixelstack);

    default:
        return;
    }
}

//needs image numbers, to match with respect location estimators and scaling functions
void ImageStacking::applyOutputNormalization(Pixelstack& pixelstack, int ch) {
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

Status ImageStacking::stackImages(const ISFVector& files, Image32& output) {

    if (files.size() < 2)
        return { false, "Must have at least two frames to stack." };
    
    if (!areImagesSameShape(files))
        return { false, "Frames must be of same dimensions." };

    auto ifpv = openFiles(files);
    if (ifpv.size() < 2)
        return { false, "Must have at least two frames of compatible file type to stack." };

    if (files[0].alignment.empty() && (m_rejection != Rejection::none && m_rej_norm != RejectionNormalization::none)) {
        emit m_ps->text("Computing Scale Estimators...");
        computeScaleEstimators(ifpv);
    }
    else {
        emit m_ps->text("Fetching Scale Estimators...");
        fetchScaleEstimators(files);
    }

    output = Image32(ifpv[0]->rows(), ifpv[0]->cols(), ifpv[0]->channels());

    PixelRows pixel_rows(ifpv.size(), output.cols());
    Pixelstack pixelstack(pixel_rows.count());

    emit m_ps->text("Stacking " + QString::number(ifpv.size()) + " Images...");

    //auto tp = getTimePoint();
    std::atomic<int> counter = 0;
    for (uint32_t ch = 0; ch < output.channels(); ++ch) {

#pragma omp parallel for firstprivate(pixelstack, pixel_rows)
        for (int y = 0; y < output.rows(); ++y) {

            //reads files
#pragma omp critical 
            {
            pixel_rows.fill(ifpv, y, ch);
            }
//#pragma omp parallel for firstprivate(pixelstack) num_threads(8)
            for (int x = 0; x < output.cols(); ++x) {

                pixel_rows.fillPixelStack(pixelstack, x, ch);

                applyRejectionNormalization(pixelstack, ch);
                pixelRejection(pixelstack);

                output(x,y,ch) = pixelIntegration(pixelstack);
            }
            counter++;
            emit m_ps->progress((counter * 100) / (output.channels() * output.rows()));
        }
    }
    m_sfv.clear();
    m_lev.clear();
    //displayTimeDuration(tp);

    if (m_rej_norm != RejectionNormalization::none)
        output.normalize();

    emit m_ps->text("Done!\n\n");
    return { true, "" };
}




void ImageStacking::PixelRows_t::fillPixelStack(Pixelstack_t& pixelstack, int x, int ch)const {

    if (pixelstack.size() != pixelstack.capacity())
        pixelstack.resize(pixelstack.capacity());

    Pixelstack ps(pixelstack.size());

    PixelRows::fillPixelStack(ps, x, ch);

    for (int i = 0; i < ps.size(); ++i) {
        pixelstack[i].value = ps[i];
        pixelstack[i].img_num = i;
        pixelstack[i].rejected = false;
    }
}

float ImageStacking::mean(const Pixelstack_t& pixelstack) {

    float mean = 0;
    uint32_t count = 0;

    for (const Pixel_t& pixel : pixelstack) {
        if (!pixel.rejected) {
            mean += pixel.value;
            count++;
        }
    }

    if (count == 0)
        return 0.0f;
    
    return mean / count;
}

float ImageStacking::standardDeviation(const Pixelstack_t& pixelstack) {

    float m = mean(pixelstack);

    uint32_t count = 0;
    double d;
    double var = 0;
    for (const Pixel_t& pixel : pixelstack) {
        if (!pixel.rejected) {
            d = pixel.value - m;
            var += d * d;
            count++;
        }
    }

    if (count == 0)
        return 0.0f;

    return sqrtf(var / count);
}

float ImageStacking::validMedian(const Pixelstack_t& pixelstack) {

    int lc = 0;
    for (int i = 0; i < pixelstack.size(); ++i, ++lc)
        if (!pixelstack[i].rejected)
            break;

    int hc = 0;
    for (int i = pixelstack.size() - 1; i >= 0; --i, ++hc)
        if (!pixelstack[i].rejected)
            break;

    return pixelstack[((pixelstack.size() - hc - lc) / 2) + lc].value;
}

float ImageStacking::median(Pixelstack_t& pixelstack) {

    std::sort(pixelstack.begin(), pixelstack.end(), Pixel_t());
    return validMedian(pixelstack);
}

float ImageStacking::min(const Pixelstack_t& pixelstack) {

    float min = std::numeric_limits<float>::max();

    for (Pixel_t pixel : pixelstack)
        if (!pixel.rejected && pixel.value < min)
            min = pixel.value;

    return min;
}

float ImageStacking::max(const Pixelstack_t& pixelstack) {

    float max = std::numeric_limits<float>::min();

    for (Pixel_t pixel : pixelstack)
        if (!pixel.rejected && pixel.value > max)
            max = pixel.value;

    return max;
}


void ImageStacking::sigmaClip(Pixelstack_t& pixelstack, float med, float sigma)const {

    float l_limit = med - sigmaLow() * sigma;
    float u_limit = med + sigmaHigh() * sigma;

    for (auto& pixel : pixelstack)
        if (pixel.value < l_limit || pixel.value > u_limit)
            pixel.rejected = true;
}

void ImageStacking::sigmaClipping(Pixelstack_t& pixelstack)const {

    std::sort(pixelstack.begin(), pixelstack.end(), Pixel_t());
    float old_stddev = 0;

    for (int iter = 0; iter < 5; ++iter) {

        //
        float median = validMedian(pixelstack);
        float stddev = standardDeviation(pixelstack);

        int vc = 0;
        for (auto& p : pixelstack)
            if (p.rejected)
                vc++;

        if (stddev == 0.0f || (old_stddev - stddev) == 0)  break;

        sigmaClip(pixelstack, median, stddev);

        old_stddev = stddev;
    }
}

void ImageStacking::winsorizedSigmaClipping(Pixelstack_t& pixelstack)const {

    std::sort(pixelstack.begin(), pixelstack.end(), Pixel_t());

    for (int iter = 0; iter < 5; iter++) {

        float median = validMedian(pixelstack);
        float stddev = standardDeviation(pixelstack);
        Pixelstack_t pixelstack_copy = pixelstack;

        float old_stddev = 0;
        float m = median;
        do {
            float m0 = m - 1.5 * stddev;
            float m1 = m + 1.5 * stddev;

            for (auto& pixel : pixelstack_copy) {
                if (pixel.value < m0)
                    pixel.value = m0;
                if (pixel.value > m1)
                    pixel.value = m1;
            }

            //
            m = validMedian(pixelstack_copy);
            old_stddev = stddev;
            stddev = 1.134 * standardDeviation(pixelstack_copy);
        } while (abs(stddev - old_stddev) / old_stddev > 0.0005);

        if (stddev == 0 || (old_stddev - stddev) == 0)  break;

        sigmaClip(pixelstack, m, stddev);
    }
}


void ImageStacking::applyRejectionNormalization(Pixelstack_t& pixelstack, int ch) {

    if (m_rejection == Rejection::none)
        return;

    using RN = RejectionNormalization;
    float m0 = m_lev[0][ch];
    switch (m_rej_norm) {
    case RN::scaling_zero_offset:
        for (int i = 1; i < pixelstack.size(); ++i)
            pixelstack[i].value = m_sfv[i][ch] * (pixelstack[i].value - m_lev[i][ch]) + m0;
        return;
    case RN::flux_equalization:
        for (int i = 1; i < pixelstack.size(); ++i)
            pixelstack[i].value = pixelstack[i].value * (m0 / m_lev[i][ch]);
        return;
    default:
        return;
    }

}

void ImageStacking::pixelRejection(Pixelstack_t& pixelstack) {

    using R = Rejection;

    switch (m_rejection) {

    case R::sigma:
        return sigmaClipping(pixelstack);

    case R::winsorized_sigma:
        return winsorizedSigmaClipping(pixelstack);

    //case percintile_clip:
        //return percintileClipping(point, pixelstack, 0.1f, 0.9f);

    default:
        return;
    }
}

void ImageStacking::outputNormalization(Pixelstack_t& pixelstack, int ch) {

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

float ImageStacking::pixelIntegration(Pixelstack_t& pixelstack) {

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


static void createRejectionMaps(const std::vector<std::unique_ptr<BitImage>>& rmv, const ISFVector& paths) {

    std::filesystem::path parent_directory = AlignmentFile::lightPathReader(paths[0].alignment).parent_path();

    parent_directory /= "RejectionMaps";

    if (std::filesystem::exists(parent_directory))
        std::filesystem::remove_all(parent_directory);

    std::filesystem::create_directory(parent_directory);

    for (int i = 0; i < rmv.size(); ++i) {
        auto path = parent_directory.string() + "//" + paths[i].light.stem().string();

        if (path.substr(path.length() - 5) == "_temp")
            path = path.substr(0, path.length() - 5);

        Bitmap bmp;
        bmp.create(path);
        bmp.write(rmv[i]->toByteImage(), true);
    }
}

//not really correct rejecting too many pixels?!
Status ImageStacking::stackImages_RejectionMap(const ISFVector& files, Image32& output) {

    if (m_rejection == Rejection::none)
        return stackImages(files, output);

    if (files.size() < 2)
        return { false, "Must have at least two frames to stack." };

    if (!areImagesSameShape(files))
        return { false, "Frames must be of same dimensions." };

    IFPVector ifpv = openFiles(files);
    if (ifpv.size() < 2)
        return { false, "Must have at least two frames of compatible file type to stack." };

    if (files[0].alignment.empty() && (m_rejection != Rejection::none && m_rej_norm != RejectionNormalization::none)) {
        emit m_ps->text("Computing Scale Estimators...");
        computeScaleEstimators(ifpv);
    }
    else {
        emit m_ps->text("Fetching Scale Estimators...");
        fetchScaleEstimators(files);
    }

    int rw = ifpv[0]->rows();
    int cl = ifpv[0]->cols();
    output = Image32(rw, cl, ifpv[0]->channels());

    std::vector<std::unique_ptr<BitImage>> rmv(ifpv.size());
    for (auto& rm : rmv)
        rm = std::make_unique<BitImage>(rw, cl, 1);

    PixelRows_t pixel_rows(ifpv.size(), output.cols());
    Pixelstack_t pixelstack(ifpv.size());

    emit m_ps->text("Stacking " + QString::number(ifpv.size()) + " Images & Generate Weight Maps...");

    std::atomic<int> counter = 0;
   // auto tp = getTimePoint();

    for (uint32_t ch = 0; ch < output.channels(); ++ch) {

#pragma omp parallel for firstprivate(pixelstack, pixel_rows)

        for (int y = 0; y < output.rows(); ++y) {
#pragma omp critical
            {
                pixel_rows.fill(ifpv, y, ch);
            }

//#pragma omp parallel for firstprivate(pixelstack)
            for (int x = 0; x < output.cols(); ++x) {

                pixel_rows.fillPixelStack(pixelstack, x, ch);

                pixelRejection(pixelstack);

                output(x, y, ch) = pixelIntegration(pixelstack);

                for (auto pixel : pixelstack)
                    if (pixel.rejected)
                        rmv[pixel.img_num]->setBit(x, y, 0, true);
            }

            counter++;
            emit m_ps->progress((counter * 100) / (output.channels() * output.rows()));
        }
    }
    m_sfv.clear();
    m_lev.clear();
    //displayTimeDuration(tp);

    emit m_ps->text("Genereating rejection maps...");
    createRejectionMaps(rmv, files);

    //if (m_normalization != Normalization::none)
        //output.normalize();
    emit m_ps->text("Done!\n\n");
    return { true, "" };
}