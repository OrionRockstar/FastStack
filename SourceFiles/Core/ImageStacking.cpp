#include "pch.h"
#include "ImageStacking.h"
#include "Drizzle.h"
#include "BitImage.h"
#include "Bitmap.h"
#include "Tiff.h"




bool ImageStacking::areImagesSameShape(const SFVector& files) {

    int r_rows = 0, r_cols = 0, r_channels = 1;

    std::unique_ptr<ImageFile> imgf;
    bool ref = true;
    for (int i = 0; i < files.size(); ++i) {

        if (FITS::isFITS(files[i].light))
            imgf = std::make_unique<FITS>(files[i].light);
        else if (TIFF::isTIFF(files[i].light))
            imgf = std::make_unique<TIFF>(files[i].light);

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
        else
            return false;
    }
    return true;
}

ImageStacking::Estimators ImageStacking::fetchEstimators(const SFVector& files) {

    Estimators est;
    std::array<float, 3> le;
    std::array<float, 3> rse = { 1,1,1 };
    AlignmentFile::estimatorReader(files[0].alignment, le, rse);
    est.location.push_back(le);
    est.scale.push_back({ 1,1,1 });

    for (int i = 1; i < files.size(); ++i) {
        std::array<float, 3> se = { 1,1,1 };
        if (!files[i].alignment.empty())
            AlignmentFile::estimatorReader(files[i].alignment, le, se);
        else {
            Image32 temp;
            FITS(files[i].light).readAny(temp);
            int n = math::min(i, 1);
            for (int ch = 0; ch < math::min<int>(temp.channels(), 3); ++ch) {
                le[ch] = temp.computeMedian(ch, true);
                if (i > 1) {
                    se[ch] = temp.computeBWMV(ch, le[ch], true);
                    le[ch] = rse[ch] / se[ch];
                }
            }
        }
        est.location.push_back(le);
        est.scale.push_back({ rse[0] / se[0], rse[1] / se[1], rse[2] / se[2] });
    }

    return est;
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




ImageStacking::PixelRows_t::PixelRows_t(int num_imgs, int width) : m_width(width), m_num_imgs(num_imgs) {
    m_size = num_imgs * width;
    m_pixels = std::vector<float>(m_size);
}

void ImageStacking::PixelRows_t::fillPixelStack(Pixelstack_t& pixelstack, int x)const {

    if (pixelstack.size() != pixelstack.capacity())
        pixelstack.resize(pixelstack.capacity());

    for (int i = 0; i < pixelstack.size(); ++i) {
        pixelstack[i].value = (*this)(x, i);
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

    for (const Pixel_t& pixel : pixelstack)
        if (!pixel.rejected && pixel.value < min)
            min = pixel.value;

    return min;
}

float ImageStacking::max(const Pixelstack_t& pixelstack) {

    float max = std::numeric_limits<float>::min();

    for (const Pixel_t& pixel : pixelstack)
        if (!pixel.rejected && pixel.value > max)
            max = pixel.value;

    return max;
}


void ImageStacking::minMaxClipping(Pixelstack_t& pixelstack)const {

    int mid = pixelstack.size() / 2;

    int num_min = math::min(mid - 1, minMaxLow());
    int num_max = math::min(mid - 1, minMaxHigh());

    std::sort(pixelstack.begin(), pixelstack.end(), Pixel_t());

    pixelstack.erase(pixelstack.begin(), pixelstack.begin() + num_min);
    pixelstack.erase(pixelstack.end() - num_max, pixelstack.end());
}

void ImageStacking::percintileClipping(Pixelstack_t& pixelstack)const {

    float med = median(pixelstack);

    if (med == 0)
        return;

    for (auto it = pixelstack.begin(); it != pixelstack.end();) {
        if ((med - it->value) / med > percentileLow() || (it->value - med) / med > percentileHigh())
            it = pixelstack.erase(it);
        else
            it++;
    }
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

            m = validMedian(pixelstack_copy);
            old_stddev = stddev;
            stddev = 1.134 * standardDeviation(pixelstack_copy);
        } while (abs(stddev - old_stddev) / old_stddev > 0.0005);

        if (stddev == 0 || (old_stddev - stddev) == 0)  break;

        sigmaClip(pixelstack, m, stddev);
    }
}

void ImageStacking::averagedSigmaClipping(Pixelstack_t& pixelstack)const {

    std::sort(pixelstack.begin(), pixelstack.end(), Pixel_t());
    float m = pixelstack[pixelstack.size() / 2].value;
    float s = 0;
    for (auto p : pixelstack) {
        double d = p.value - m;
        s += (d * d / m);
    }
    s = sqrt(s / pixelstack.size());

    float old_stddev = 0;
    for (int iter = 0; iter < 5; ++iter) {
        m = pixelstack[pixelstack.size() / 2].value;
        float stddev = s * sqrtf(m);

        if (stddev == 0 || (old_stddev - stddev) == 0)  break;

        sigmaClip(pixelstack, m, stddev);

        old_stddev = stddev;
    }
}

void ImageStacking::linearFitClipping(Pixelstack_t& pixelstack)const {

    std::sort(pixelstack.begin(), pixelstack.end(), Pixel_t());

    float old_sigma = 0;
    for (int iter = 0; iter < 5; ++iter) {

        Matrix points(pixelstack.size(), 2);
        Matrix pixs(pixelstack.size());

        for (int i = 0; i < pixelstack.size(); ++i) {
            points.setRow(i, { 1.0,double(i) });
            pixs[i] = pixelstack[i].value;
        }

        Matrix c = Matrix::leastSquares(points, pixs);
        double b = c[0];
        double a = c[1];

        float sigma = 0;
        for (int i = 0; i < pixelstack.size(); ++i)
            sigma += abs(pixelstack[i].value - (a * i + b));

        sigma /= pixelstack.size();

        if (sigma == 0 || (old_sigma - sigma) == 0)  break;

        int i = 0;
        for (auto it = pixelstack.begin(); it != pixelstack.end(); ++i) {
            float v = a * i + b;
            if ((v - it->value) / sigma > linearFitLow() || (it->value - v) / sigma > linearFitHigh())
                it = pixelstack.erase(it);
            else
                it++;
        }
        old_sigma = sigma;
    }
}


void ImageStacking::rejectionNormalization(Pixelstack_t& pixelstack, const Estimators& est, int ch)const {

    using RN = RejectionNormalization;
    float m0 = est.location[0][ch];
    float s0 = est.scale[0][ch];

    switch (m_rej_norm) {
    case RN::scaling_zero_offset:
        for (int i = 1; i < pixelstack.size(); ++i)
            pixelstack[i].value = ((s0 / est.scale[i][ch]) * (pixelstack[i].value - est.location[i][ch])) + m0;
        return;
    case RN::flux_equalization:
        for (int i = 1; i < pixelstack.size(); ++i)
            pixelstack[i].value = pixelstack[i].value * (m0 / est.location[i][ch]);
        return;
    default:
        return;
    }

}

void ImageStacking::pixelRejection(Pixelstack_t& pixelstack) {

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

void ImageStacking::outputNormalization(Pixelstack_t& pixelstack, const Estimators& est, int ch)const {

    using ON = OutputNormalization;
    float m0 = est.location[0][ch];
    float s0 = est.scale[0][ch];

    switch (m_out_norm) {
    case ON::additive: {
        for (auto& p : pixelstack)
            if (p.img_num != 0 && !p.rejected)
                p.value = p.value - est.location[p.img_num][ch] + m0;
        return;
    }
    case ON::multiplicative: {
        for (auto& p : pixelstack)
            if (p.img_num != 0 && !p.rejected)
                p.value = p.value * m0 / (m0 / est.location[p.img_num][ch]);
        return;
    }
    case ON::additive_scaling: {
        for (auto& p : pixelstack)
            if (p.img_num != 0 && !p.rejected)
                p.value = ((s0 / est.scale[p.img_num][ch]) * (p.value - est.location[p.img_num][ch])) + m0;
        return;
    }
    case ON::multiplicative_scaling: {
        for (auto& p : pixelstack)
            if (p.img_num != 0 && !p.rejected)
                p.value = (s0 / est.scale[p.img_num][ch]) * p.value * (m0 / est.location[p.img_num][ch]);
        return;
    }
    default:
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


static void createRejectionMaps(const std::vector<std::unique_ptr<BitImage>>& rmv, const SFVector& paths) {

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


Status ImageStacking::stackImages(SFVector files, Image32& output) {

    if (files.size() < 2)
        return { false, "Must have at least two frames to stack." };

    if (!areImagesSameShape(files))
        return { false, "Frames must be of same dimensions." };


    FITSReader fits(files);
    int img_count = fits.count();

    if (img_count < 2)
        return { false, "Must have at least two frames of compatible file type to stack." };

    //if (m_rej_norm != RejectionNormalization::none || m_out_norm != OutputNormalization::none)
    emit m_ps->text("Fetching Scale Estimators...");
    auto est = fetchEstimators(files);

    output = Image32(fits.rows(), fits.cols(), fits.channels());

    std::vector<std::unique_ptr<BitImage>> rmv;
    if (weightMapsEnabled()) {
        rmv.reserve(img_count);
        for (int i = 0; i < img_count; ++i)
            rmv.emplace_back(std::make_unique<BitImage>(output.rows(), output.cols(), output.channels()));
    }

    QString s = (weightMapsEnabled()) ? " Images & Generate Weight Maps..." : " Images...";
    emit m_ps->text("Stacking " + QString::number(img_count) + s);

    std::atomic<int> counter = 0;
    std::atomic<int> progress = 0;
    std::atomic<int> old_progress = -1;
   // auto tp = getTimePoint();

    for (uint32_t ch = 0; ch < output.channels(); ++ch) {

        Threads::run([&, this, img_count](uint32_t start, uint32_t end) {

            PixelRows_t pixel_rows(img_count, output.cols());
            Pixelstack_t pixelstack(pixel_rows.count());
            int total = output.channels() * output.rows();

            for (int y = start; y < end; ++y) {

                fits.fillPixelRows(pixel_rows, y, ch);

                for (int x = 0; x < output.cols(); ++x) {

                    pixel_rows.fillPixelStack(pixelstack, x);

                    rejectionNormalization(pixelstack, est, ch);
                    pixelRejection(pixelstack);
                    outputNormalization(pixelstack, est, ch);

                    output(x, y, ch) = pixelIntegration(pixelstack);

                    if (weightMapsEnabled())
                        for (const auto& pixel : pixelstack)
                            if (pixel.rejected)
                                rmv[pixel.img_num]->setBit(x, y, ch, true);
                }

                progress = (++counter * 100) / total;

                if (progress != old_progress) {
                    emit m_ps->progress(progress);
                    old_progress = progress.load();
                }
            }
            }, output.rows());
    }

    //displayTimeDuration(tp);

    if (weightMapsEnabled()) {
        emit m_ps->text("Genereating rejection maps...");
        createRejectionMaps(rmv, files);
    }

    //if (m_normalization != Normalization::none)
        //output.normalize();
    emit m_ps->text("Done!\n\n");

    return Status();
}