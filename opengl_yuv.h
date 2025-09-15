#ifndef OPENGL_YUV_H
#define OPENGL_YUV_H

#include <QOpenGLWidget>
#include <QOpenGLFunctions>
#include <QOpenGLBuffer>
#include <QOpenGLShaderProgram>
#include <QOpenGLTexture>

#define ATTRIB_VERTEX   3
#define ATTRIB_TEXTURE  4

QT_FORWARD_DECLARE_CLASS(QOpenGLShaderProgram)
QT_FORWARD_DECLARE_CLASS(QOpenGLTexture)


class uOpenglYuv : public QOpenGLWidget, protected QOpenGLFunctions
{
    Q_OBJECT

public:
    explicit uOpenglYuv(QWidget *parent = 0);
    ~uOpenglYuv();
    void setFrameSize(int w, int h, unsigned char *fb);

protected:
    void initializeGL() Q_DECL_OVERRIDE;
    void paintGL() Q_DECL_OVERRIDE;
    void mousePressEvent(QMouseEvent *);
    void mouseReleaseEvent(QMouseEvent *);
    void mouseDoubleClickEvent(QMouseEvent *);
    void mouseMoveEvent(QMouseEvent *);

private:
    QOpenGLShaderProgram *m_program;

public:
    unsigned short vW, vH;
    unsigned char *pRGB;

    GLuint textureRGB;
    GLuint TextureID0;

Q_SIGNALS:
    void mouseDoubleClickNotice(int);
};

#endif // OPENGL_YUV_H
