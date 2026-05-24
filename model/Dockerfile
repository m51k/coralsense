# FROM rocm/pytorch:rocm7.2_ubuntu24.04_py3.12_pytorch_release_2.9.1
FROM rocm/pytorch-nightly:2026-01-21-rocm7.1.1

ARG USERNAME=jenkins
RUN usermod -aG video ${USERNAME}

RUN pip install --no-cache-dir \
    jupyter==1.1.1 \
    ipywidgets==8.1.8 \
    tqdm==4.67.1 \
    kagglehub==0.4.2 \
    datasets==4.5.0 \
    timm==1.0.24 \
    scikit-learn==1.7.2 \
    optuna==4.7.0 \
    python-dotenv==1.2.1 \
    matplotlib==3.10.8 \
    seaborn==0.13.2 \
	comet-ml==3.56.0 \
	optuna-integration==4.7.0 \
    roboflow==1.2.16

WORKDIR /code

RUN chown ${USERNAME}:${USERNAME} /code

USER ${USERNAME}

EXPOSE 8888

CMD ["jupyter", "notebook", "--ip=0.0.0.0", "--port=8888", "--no-browser", "--NotebookApp.token=''", "/code"]