#include "ui/widgets/ImageView.h"

namespace Rival {

ImageView::ImageView(const ImageVisual& image)
{
    setImage(image);
}

void ImageView::setImage(const ImageVisual& image)
{
    setVisual(image);
}

}  // namespace Rival
